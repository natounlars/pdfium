// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/tree_traversal_util.h"

#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "core/fxcrt/span.h"

namespace pdfium {

namespace {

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

std::map<NodeId, int> CalculateReferenceCounts(pdfium::span<const NodeId> roots,
                                               const AdjacencyMap& adj) {
  std::set<NodeId> all_nodes;
  for (NodeId root : roots) {
    all_nodes.insert(root);
  }
  for (const auto& it : adj) {
    all_nodes.insert(it.first);
    for (NodeId target : it.second) {
      all_nodes.insert(target);
    }
  }

  if (all_nodes.empty()) {
    return {};
  }

  const size_t total_nodes = all_nodes.size() + 1;
  std::map<NodeId, size_t> node_to_index;
  std::vector<NodeId> index_to_node(total_nodes, 0);

  size_t current_index = 0;
  for (NodeId node : all_nodes) {
    ++current_index;
    node_to_index[node] = current_index;
    index_to_node[current_index] = node;
  }

  // `succ[0]` corresponds to the virtual root.
  std::vector<std::vector<size_t>> succ(total_nodes);
  for (const auto& it : adj) {
    auto from_it = node_to_index.find(it.first);
    if (from_it == node_to_index.end()) {
      continue;
    }
    const size_t u = from_it->second;
    for (NodeId target : it.second) {
      auto to_it = node_to_index.find(target);
      if (to_it != node_to_index.end()) {
        succ[u].push_back(to_it->second);
      }
    }
  }

  // Iterative DFS to build DFS tree and numbering from virtual root 0.
  std::vector<size_t> dfnum(total_nodes, 0);
  std::vector<size_t> vertex(total_nodes + 1, 0);
  std::vector<size_t> parent(total_nodes, 0);
  size_t dfs_time = 0;

  dfnum[0] = ++dfs_time;
  vertex[dfs_time] = 0;

  std::vector<size_t> root_candidates;
  root_candidates.reserve(roots.size() + total_nodes);
  for (NodeId root : roots) {
    auto it = node_to_index.find(root);
    if (it != node_to_index.end()) {
      root_candidates.push_back(it->second);
    }
  }
  for (size_t i = 1; i < total_nodes; ++i) {
    root_candidates.push_back(i);
  }

  for (size_t cand : root_candidates) {
    if (dfnum[cand] != 0) {
      continue;
    }
    succ[0].push_back(cand);
    dfnum[cand] = ++dfs_time;
    vertex[dfs_time] = cand;
    parent[cand] = 0;

    std::vector<DfsFrame> stack;
    stack.push_back({cand, 0});
    while (!stack.empty()) {
      const size_t u = stack.back().node_index;
      size_t& idx = stack.back().edge_index;
      if (idx < succ[u].size()) {
        const size_t v = succ[u][idx++];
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
  }

  std::vector<std::vector<size_t>> pred(total_nodes);
  for (size_t u = 0; u < total_nodes; ++u) {
    for (size_t v : succ[u]) {
      pred[v].push_back(u);
    }
  }

  // Lengauer-Tarjan algorithm to compute immediate dominators.
  std::vector<size_t> ancestor(total_nodes, 0);
  std::vector<size_t> label(total_nodes);
  std::vector<size_t> semi(total_nodes);
  for (size_t i = 0; i < total_nodes; ++i) {
    label[i] = i;
    semi[i] = i;
  }
  std::vector<size_t> idom(total_nodes, 0);
  std::vector<std::vector<size_t>> bucket(total_nodes);

  for (size_t i = dfs_time; i > 1; --i) {
    const size_t w = vertex[i];
    for (size_t v : pred[w]) {
      const size_t u = Eval(v, &ancestor, &label, semi, dfnum);
      if (dfnum[semi[u]] < dfnum[semi[w]]) {
        semi[w] = semi[u];
      }
    }
    bucket[semi[w]].push_back(w);
    Link(parent[w], w, &ancestor);
    const size_t p = parent[w];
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
  std::vector<std::vector<size_t>> dom_children(total_nodes);
  for (size_t i = 1; i < total_nodes; ++i) {
    dom_children[idom[i]].push_back(i);
  }

  // Iterative Euler tour on the dominator tree to record discovery and exit
  // times for O(1) dominance queries.
  std::vector<size_t> tin(total_nodes, 0);
  std::vector<size_t> tout(total_nodes, 0);
  size_t timer = 0;

  std::vector<DfsFrame> euler_stack;
  tin[0] = ++timer;
  euler_stack.push_back({0, 0});
  while (!euler_stack.empty()) {
    const size_t u = euler_stack.back().node_index;
    size_t& idx = euler_stack.back().edge_index;
    if (idx < dom_children[u].size()) {
      const size_t child = dom_children[u][idx++];
      tin[child] = ++timer;
      euler_stack.push_back({child, 0});
    } else {
      tout[u] = ++timer;
      euler_stack.pop_back();
    }
  }

  auto dominates = [&](size_t d, size_t u) {
    return tin[d] <= tin[u] && tout[u] <= tout[d];
  };

  std::map<NodeId, int> ref_counts;
  for (NodeId root : roots) {
    if (root != 0) {
      ref_counts[root] = 1;
    }
  }

  // Count references from reachable non-self edges that are not back-edges
  // (i.e. edges where the destination does not dominate the source).
  for (size_t u = 1; u < total_nodes; ++u) {
    for (size_t v : succ[u]) {
      const NodeId orig_v = index_to_node[v];
      if (orig_v == 0 || u == v || dominates(v, u)) {
        continue;
      }
      ++ref_counts[orig_v];
    }
  }

  return ref_counts;
}

}  // namespace pdfium
