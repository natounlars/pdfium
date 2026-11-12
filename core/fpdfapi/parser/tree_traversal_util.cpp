// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/tree_traversal_util.h"

#include <stddef.h>
#include <stdint.h>

#include <map>
#include <set>
#include <utility>
#include <vector>

#include "core/fxcrt/check_op.h"
#include "core/fxcrt/span.h"
#include "core/fxcrt/unowned_ptr.h"

namespace pdfium {

namespace {

// Computes reference counts over an `AdjacencyMap` using iterative
// Lengauer-Tarjan dominator analysis to ignore self-references and ancestor
// back-edges (cycles).
class DominatorTraverser {
 public:
  explicit DominatorTraverser(const AdjacencyMap* adjacency_map)
      : adjacency_map_(adjacency_map) {}

  void Calculate(pdfium::span<const NodeId> roots) {
    if (!IndexNodes(roots)) {
      return;
    }
    BuildGraph(roots);
    BuildDfsSpanningTree();
    ComputeImmediateDominators();
    ComputeDominatorEulerTour();
    CountNonBackEdgeReferences(roots);
  }

  RefcountMap TakeResult() { return std::move(ref_counts_); }

 private:
  // Index 0 is reserved exclusively as the null/unvisited/unlinked sentinel for
  // Lengauer-Tarjan; `kVirtualRoot` is vertex 1, and graph nodes start at 2.
  static constexpr size_t kVirtualRoot = 1;

  struct Frame {
    size_t node_index;
    size_t edge_index = 0;
  };

  bool IndexNodes(pdfium::span<const NodeId> roots) {
    std::set<NodeId> all_nodes;
    for (NodeId root : roots) {
      all_nodes.insert(root);
    }
    for (const auto& [source, targets] : *adjacency_map_) {
      all_nodes.insert(source);
      for (NodeId target : targets) {
        all_nodes.insert(target);
      }
    }
    if (all_nodes.empty()) {
      return false;
    }

    total_slots_ = all_nodes.size() + 2;
    index_to_node_.assign(total_slots_, 0);

    size_t current_index = kVirtualRoot;
    for (NodeId node : all_nodes) {
      ++current_index;
      node_to_index_[node] = current_index;
      index_to_node_[current_index] = node;
    }
    DCHECK_EQ(current_index + 1, total_slots_);
    return true;
  }

  void BuildGraph(pdfium::span<const NodeId> roots) {
    // Wire `kVirtualRoot` to all explicit `roots` upfront so an earlier root
    // whose outgoing edges reach a later root cannot mask the later root's
    // entry edge from `kVirtualRoot`.
    succ_.resize(total_slots_);
    for (NodeId root : roots) {
      succ_[kVirtualRoot].push_back(node_to_index_.at(root));
    }
    for (const auto& [source, targets] : *adjacency_map_) {
      const size_t u = node_to_index_.at(source);
      for (NodeId target : targets) {
        succ_[u].push_back(node_to_index_.at(target));
      }
    }
  }

  void RunDfsFrom(size_t start) {
    stack_.push_back({start, 0});
    while (!stack_.empty()) {
      const size_t u = stack_.back().node_index;
      const size_t edge_idx = stack_.back().edge_index;
      if (edge_idx < succ_[u].size()) {
        stack_.back().edge_index++;
        const size_t v = succ_[u][edge_idx];
        if (dfnum_[v] == 0) {
          dfnum_[v] = ++dfs_time_;
          vertex_[dfs_time_] = v;
          parent_[v] = u;
          stack_.push_back({v, 0});
        }
      } else {
        stack_.pop_back();
      }
    }
  }

  void BuildDfsSpanningTree() {
    dfnum_.assign(total_slots_, 0);
    vertex_.assign(total_slots_, 0);
    parent_.assign(total_slots_, 0);

    dfnum_[kVirtualRoot] = ++dfs_time_;
    vertex_[dfs_time_] = kVirtualRoot;
    RunDfsFrom(kVirtualRoot);

    // Attach any disconnected components not reachable from `roots`.
    for (size_t cand = kVirtualRoot + 1; cand < total_slots_; ++cand) {
      if (dfnum_[cand] != 0) {
        continue;
      }
      succ_[kVirtualRoot].push_back(cand);
      dfnum_[cand] = ++dfs_time_;
      vertex_[dfs_time_] = cand;
      parent_[cand] = kVirtualRoot;
      RunDfsFrom(cand);
    }
    DCHECK_EQ(dfs_time_ + 1, total_slots_);

    pred_.resize(total_slots_);
    for (size_t u = kVirtualRoot; u < total_slots_; ++u) {
      for (size_t v : succ_[u]) {
        pred_[v].push_back(u);
      }
    }
  }

  void Compress(size_t v) {
    if (ancestor_[v] == 0 || ancestor_[ancestor_[v]] == 0) {
      return;
    }
    std::vector<size_t> path;
    for (size_t curr = v; ancestor_[ancestor_[curr]] != 0;
         curr = ancestor_[curr]) {
      path.push_back(curr);
    }
    for (auto it = path.rbegin(); it != path.rend(); ++it) {
      const size_t node = *it;
      const size_t parent_node = ancestor_[node];
      if (dfnum_[semi_[label_[parent_node]]] < dfnum_[semi_[label_[node]]]) {
        label_[node] = label_[parent_node];
      }
      ancestor_[node] = ancestor_[parent_node];
    }
  }

  size_t Eval(size_t v) {
    if (ancestor_[v] == 0) {
      return label_[v];
    }
    Compress(v);
    return label_[v];
  }

  void Link(size_t v, size_t w) { ancestor_[w] = v; }

  void ComputeImmediateDominators() {
    ancestor_.assign(total_slots_, 0);
    label_.assign(total_slots_, 0);
    semi_.assign(total_slots_, 0);
    for (size_t i = kVirtualRoot; i < total_slots_; ++i) {
      label_[i] = i;
      semi_[i] = i;
    }
    idom_.assign(total_slots_, 0);
    std::vector<std::vector<size_t>> bucket(total_slots_);

    for (size_t i = dfs_time_; i > 1; --i) {
      const size_t w = vertex_[i];
      for (size_t v : pred_[w]) {
        const size_t u = Eval(v);
        if (dfnum_[semi_[u]] < dfnum_[semi_[w]]) {
          semi_[w] = semi_[u];
        }
      }
      bucket[semi_[w]].push_back(w);
      const size_t p = parent_[w];
      Link(p, w);
      for (size_t v : bucket[p]) {
        const size_t u = Eval(v);
        idom_[v] = (semi_[u] == semi_[v]) ? p : u;
      }
      bucket[p].clear();
    }

    for (size_t i = 2; i <= dfs_time_; ++i) {
      const size_t w = vertex_[i];
      if (idom_[w] != semi_[w]) {
        idom_[w] = idom_[idom_[w]];
      }
    }
  }

  void ComputeDominatorEulerTour() {
    std::vector<std::vector<size_t>> dom_children(total_slots_);
    for (size_t v = kVirtualRoot + 1; v < total_slots_; ++v) {
      dom_children[idom_[v]].push_back(v);
    }

    tin_.assign(total_slots_, 0);
    tout_.assign(total_slots_, 0);
    size_t timer = 0;

    tin_[kVirtualRoot] = ++timer;
    stack_.push_back({kVirtualRoot, 0});
    while (!stack_.empty()) {
      const size_t u = stack_.back().node_index;
      const size_t edge_idx = stack_.back().edge_index;
      if (edge_idx < dom_children[u].size()) {
        stack_.back().edge_index++;
        const size_t child = dom_children[u][edge_idx];
        tin_[child] = ++timer;
        stack_.push_back({child, 0});
      } else {
        tout_[u] = ++timer;
        stack_.pop_back();
      }
    }
  }

  bool Dominates(size_t d, size_t u) const {
    return tin_[d] <= tin_[u] && tout_[u] <= tout_[d];
  }

  void CountNonBackEdgeReferences(pdfium::span<const NodeId> roots) {
    for (NodeId root : roots) {
      ++ref_counts_[root];
    }

    // Count references from non-self edges that are not back-edges (i.e. edges
    // where the destination does not dominate the source).
    for (size_t u = kVirtualRoot + 1; u < total_slots_; ++u) {
      for (size_t v : succ_[u]) {
        if (u == v || Dominates(v, u)) {
          continue;
        }
        ++ref_counts_[index_to_node_[v]];
      }
    }
  }

  UnownedPtr<const AdjacencyMap> const adjacency_map_;
  size_t total_slots_ = 0;
  size_t dfs_time_ = 0;
  std::map<NodeId, size_t> node_to_index_;
  std::vector<NodeId> index_to_node_;
  std::vector<std::vector<size_t>> succ_;
  std::vector<std::vector<size_t>> pred_;
  std::vector<Frame> stack_;
  std::vector<size_t> dfnum_;
  std::vector<size_t> vertex_;
  std::vector<size_t> parent_;
  std::vector<size_t> ancestor_;
  std::vector<size_t> label_;
  std::vector<size_t> semi_;
  std::vector<size_t> idom_;
  std::vector<size_t> tin_;
  std::vector<size_t> tout_;
  RefcountMap ref_counts_;
};

}  // namespace

RefcountMap CalculateReferenceCounts(pdfium::span<const NodeId> roots,
                                     const AdjacencyMap& adjacency_map) {
  DominatorTraverser traverser(&adjacency_map);
  traverser.Calculate(roots);
  return traverser.TakeResult();
}

}  // namespace pdfium
