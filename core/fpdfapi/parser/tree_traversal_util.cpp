// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/tree_traversal_util.h"

#include <stddef.h>
#include <stdint.h>

#include <map>
#include <set>
#include <vector>

#include "core/fxcrt/containers/contains.h"
#include "core/fxcrt/span.h"

namespace pdfium {

namespace {

struct DfsFrame {
  NodeId node;
  size_t child_index;
};

// Given a root, traverses `adjacency_map` using an iterative DFS with an
// explicit stack, ignoring self-references and back-edges (cycles). Increments
// reference counts for discovered forward-, cross-, and tree-edges.
void TraverseDfs(NodeId root,
                 const AdjacencyMap& adjacency_map,
                 std::vector<DfsFrame>* stack,
                 std::set<NodeId>* current_path,
                 std::set<NodeId>* visited,
                 RefcountMap* ref_counts) {
  if (Contains(*visited, root)) {
    return;
  }
  stack->push_back({root, 0});
  current_path->insert(root);

  while (!stack->empty()) {
    const NodeId current_node = stack->back().node;
    const size_t current_child_index = stack->back().child_index;
    auto it = adjacency_map.find(current_node);
    if (it != adjacency_map.end() && current_child_index < it->second.size()) {
      const NodeId child = it->second[current_child_index];
      stack->back().child_index++;

      if (child == current_node || Contains(*current_path, child)) {
        // Self-reference or back-edge (cycle).
        continue;
      }

      ++(*ref_counts)[child];

      if (Contains(*visited, child)) {
        // Cross-edge or forward-edge in DAG: already explored.
        continue;
      }

      // Tree-edge: advance into unvisited node.
      current_path->insert(child);
      stack->push_back({child, 0});
    } else {
      current_path->erase(current_node);
      visited->insert(current_node);
      stack->pop_back();
    }
  }
}

}  // namespace

RefcountMap CalculateReferenceCounts(pdfium::span<const NodeId> roots,
                                     const AdjacencyMap& adjacency_map) {
  RefcountMap ref_counts;
  for (NodeId root : roots) {
    ++ref_counts[root];
  }

  std::vector<DfsFrame> stack;
  std::set<NodeId> current_path;
  std::set<NodeId> visited;

  for (NodeId root : roots) {
    TraverseDfs(root, adjacency_map, &stack, &current_path, &visited,
                &ref_counts);
  }

  for (const auto& it : adjacency_map) {
    TraverseDfs(it.first, adjacency_map, &stack, &current_path, &visited,
                &ref_counts);
  }

  return ref_counts;
}

}  // namespace pdfium
