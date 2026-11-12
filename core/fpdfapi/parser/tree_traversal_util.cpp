// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/tree_traversal_util.h"

#include <stddef.h>
#include <stdint.h>

#include <map>
#include <set>
#include <vector>

#include "core/fxcrt/check_op.h"
#include "core/fxcrt/span.h"

namespace pdfium {

namespace {

// Index 0 is reserved exclusively as the null/unvisited/unlinked sentinel for
// Lengauer-Tarjan; `kVirtualRoot` is vertex 1, and graph nodes start at 2.
constexpr size_t kVirtualRoot = 1;

struct DfsFrame {
  size_t node_index;
  size_t edge_index;
};

void Compress(size_t v,
              std::vector<size_t>* ancestor,
              std::vector<size_t>* label,
              const std::vector<size_t>& semi,
              const std::vector<size_t>& dfnum) {
  if ((*ancestor)[v] == 0 || (*ancestor)[(*ancestor)[v]] == 0) {
    return;
  }
  std::vector<size_t> path;
  for (size_t curr = v; (*ancestor)[(*ancestor)[curr]] != 0;
       curr = (*ancestor)[curr]) {
    path.push_back(curr);
  }
  for (auto it = path.rbegin(); it != path.rend(); ++it) {
    size_t node = *it;
    size_t parent_node = (*ancestor)[node];
    if (dfnum[semi[(*label)[parent_node]]] < dfnum[semi[(*label)[node]]]) {
      (*label)[node] = (*label)[parent_node];
    }
    (*ancestor)[node] = (*ancestor)[parent_node];
  }
}

size_t Eval(size_t v,
            std::vector<size_t>* ancestor,
            std::vector<size_t>* label,
            const std::vector<size_t>& semi,
            const std::vector<size_t>& dfnum) {
  if ((*ancestor)[v] == 0) {
    return (*label)[v];
  }
  Compress(v, ancestor, label, semi, dfnum);
  return (*label)[v];
}

void Link(size_t v, size_t w, std::vector<size_t>* ancestor) {
  (*ancestor)[w] = v;
}

}  // namespace

RefcountMap CalculateReferenceCounts(pdfium::span<const NodeId> roots,
                                     const AdjacencyMap& adjacency_map) {
  std::set<NodeId> all_nodes;
  for (NodeId root : roots) {
    all_nodes.insert(root);
  }
  for (const auto& [source, targets] : adjacency_map) {
    all_nodes.insert(source);
    for (NodeId target : targets) {
      all_nodes.insert(target);
    }
  }

  if (all_nodes.empty()) {
    return {};
  }

  const size_t total_slots = all_nodes.size() + 2;
  std::map<NodeId, size_t> node_to_index;
  std::vector<NodeId> index_to_node(total_slots, 0);

  size_t current_index = kVirtualRoot;
  for (NodeId node : all_nodes) {
    ++current_index;
    node_to_index[node] = current_index;
    index_to_node[current_index] = node;
  }
  DCHECK_EQ(current_index + 1, total_slots);

  // Wire `kVirtualRoot` to all explicit `roots` upfront so an earlier root
  // whose outgoing edges reach a later root cannot mask the later root's entry
  // edge from `kVirtualRoot`.
  std::vector<std::vector<size_t>> succ(total_slots);
  for (NodeId root : roots) {
    succ[kVirtualRoot].push_back(node_to_index.at(root));
  }
  for (const auto& [source, targets] : adjacency_map) {
    const size_t u = node_to_index.at(source);
    for (NodeId target : targets) {
      succ[u].push_back(node_to_index.at(target));
    }
  }

  // Iterative DFS to build the spanning tree and numbering from `kVirtualRoot`.
  std::vector<size_t> dfnum(total_slots, 0);
  std::vector<size_t> vertex(total_slots, 0);
  std::vector<size_t> parent(total_slots, 0);
  size_t dfs_time = 0;

  std::vector<DfsFrame> stack;
  auto run_dfs = [&](size_t start) {
    stack.push_back({start, 0});
    while (!stack.empty()) {
      const size_t u = stack.back().node_index;
      const size_t edge_idx = stack.back().edge_index;
      if (edge_idx < succ[u].size()) {
        stack.back().edge_index++;
        const size_t v = succ[u][edge_idx];
        if (dfnum[v] == 0) {
          dfnum[v] = ++dfs_time;
          vertex[dfs_time] = v;
          parent[v] = u;
          stack.push_back({v, 0});
        }
      } else {
        stack.pop_back();
      }
    }
  };

  dfnum[kVirtualRoot] = ++dfs_time;
  vertex[dfs_time] = kVirtualRoot;
  run_dfs(kVirtualRoot);

  // Attach any disconnected components not reachable from `roots`.
  for (size_t cand = kVirtualRoot + 1; cand < total_slots; ++cand) {
    if (dfnum[cand] != 0) {
      continue;
    }
    succ[kVirtualRoot].push_back(cand);
    dfnum[cand] = ++dfs_time;
    vertex[dfs_time] = cand;
    parent[cand] = kVirtualRoot;
    run_dfs(cand);
  }
  DCHECK_EQ(dfs_time + 1, total_slots);

  std::vector<std::vector<size_t>> pred(total_slots);
  for (size_t u = kVirtualRoot; u < total_slots; ++u) {
    for (size_t v : succ[u]) {
      pred[v].push_back(u);
    }
  }

  // Lengauer-Tarjan algorithm to compute immediate dominators.
  std::vector<size_t> ancestor(total_slots, 0);
  std::vector<size_t> label(total_slots, 0);
  std::vector<size_t> semi(total_slots, 0);
  for (size_t i = kVirtualRoot; i < total_slots; ++i) {
    label[i] = i;
    semi[i] = i;
  }
  std::vector<size_t> idom(total_slots, 0);
  std::vector<std::vector<size_t>> bucket(total_slots);

  for (size_t i = dfs_time; i > 1; --i) {
    const size_t w = vertex[i];
    for (size_t v : pred[w]) {
      const size_t u = Eval(v, &ancestor, &label, semi, dfnum);
      if (dfnum[semi[u]] < dfnum[semi[w]]) {
        semi[w] = semi[u];
      }
    }
    bucket[semi[w]].push_back(w);
    const size_t p = parent[w];
    Link(p, w, &ancestor);
    for (size_t v : bucket[p]) {
      const size_t u = Eval(v, &ancestor, &label, semi, dfnum);
      idom[v] = (semi[u] == semi[v]) ? p : u;
    }
    bucket[p].clear();
  }

  for (size_t i = 2; i <= dfs_time; ++i) {
    const size_t w = vertex[i];
    if (idom[w] != semi[w]) {
      idom[w] = idom[idom[w]];
    }
  }

  // Build dominator tree adjacency list.
  std::vector<std::vector<size_t>> dom_children(total_slots);
  for (size_t v = kVirtualRoot + 1; v < total_slots; ++v) {
    dom_children[idom[v]].push_back(v);
  }

  // Iterative Euler tour on the dominator tree to record discovery and exit
  // times for O(1) dominance queries.
  std::vector<size_t> tin(total_slots, 0);
  std::vector<size_t> tout(total_slots, 0);
  size_t timer = 0;

  tin[kVirtualRoot] = ++timer;
  stack.push_back({kVirtualRoot, 0});
  while (!stack.empty()) {
    const size_t u = stack.back().node_index;
    const size_t edge_idx = stack.back().edge_index;
    if (edge_idx < dom_children[u].size()) {
      stack.back().edge_index++;
      const size_t child = dom_children[u][edge_idx];
      tin[child] = ++timer;
      stack.push_back({child, 0});
    } else {
      tout[u] = ++timer;
      stack.pop_back();
    }
  }

  auto dominates = [&](size_t d, size_t u) {
    return tin[d] <= tin[u] && tout[u] <= tout[d];
  };

  RefcountMap ref_counts;
  for (NodeId root : roots) {
    ++ref_counts[root];
  }

  // Count references from non-self edges that are not back-edges (i.e. edges
  // where the destination does not dominate the source).
  for (size_t u = kVirtualRoot + 1; u < total_slots; ++u) {
    for (size_t v : succ[u]) {
      if (u == v || dominates(v, u)) {
        continue;
      }
      ++ref_counts[index_to_node[v]];
    }
  }

  return ref_counts;
}

}  // namespace pdfium
