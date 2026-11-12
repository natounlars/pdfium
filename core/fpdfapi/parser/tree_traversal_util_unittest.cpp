// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/tree_traversal_util.h"

#include <stdint.h>

#include <map>
#include <vector>

#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

using testing::ElementsAre;
using testing::Pair;

namespace pdfium {

TEST(TreeTraversalUtilTest, EmptyGraph) {
  AdjacencyMap adj;
  std::map<NodeId, int> counts = CalculateReferenceCounts({}, adj);
  EXPECT_TRUE(counts.empty());
}

TEST(TreeTraversalUtilTest, SingleNodeRoot) {
  AdjacencyMap adj;
  std::map<NodeId, int> counts = CalculateReferenceCounts({1}, adj);
  EXPECT_THAT(counts, ElementsAre(Pair(1, 1)));
}

TEST(TreeTraversalUtilTest, DuplicateRoots) {
  AdjacencyMap adj = {{1, {2}}};
  std::map<NodeId, int> counts = CalculateReferenceCounts({1, 1}, adj);
  EXPECT_THAT(counts, ElementsAre(Pair(1, 2), Pair(2, 1)));
}

TEST(TreeTraversalUtilTest, SimpleTree) {
  // 1 -> 2
  // 1 -> 3
  AdjacencyMap adj = {{1, {2, 3}}};
  std::map<NodeId, int> counts = CalculateReferenceCounts({1}, adj);
  EXPECT_THAT(counts, ElementsAre(Pair(1, 1), Pair(2, 1), Pair(3, 1)));
}

TEST(TreeTraversalUtilTest, DiamondDAGCrossEdge) {
  // 1 -> 2, 3
  // 2 -> 4
  // 3 -> 4
  AdjacencyMap adj = {{1, {2, 3}}, {2, {4}}, {3, {4}}};
  std::map<NodeId, int> counts = CalculateReferenceCounts({1}, adj);
  EXPECT_THAT(counts,
              ElementsAre(Pair(1, 1), Pair(2, 1), Pair(3, 1), Pair(4, 2)));
}

TEST(TreeTraversalUtilTest, CycleIgnored) {
  // 1 -> 2 -> 3 -> 2
  AdjacencyMap adj = {{1, {2}}, {2, {3}}, {3, {2}}};
  std::map<NodeId, int> counts = CalculateReferenceCounts({1}, adj);
  EXPECT_THAT(counts, ElementsAre(Pair(1, 1), Pair(2, 1), Pair(3, 1)));
}

TEST(TreeTraversalUtilTest, SelfLoopIgnored) {
  // 1 -> 2 -> 2
  AdjacencyMap adj = {{1, {2}}, {2, {2}}};
  std::map<NodeId, int> counts = CalculateReferenceCounts({1}, adj);
  EXPECT_THAT(counts, ElementsAre(Pair(1, 1), Pair(2, 1)));
}

TEST(TreeTraversalUtilTest, ForwardEdge) {
  // 1 -> 2 -> 3
  // 1 -> 3
  AdjacencyMap adj = {{1, {2, 3}}, {2, {3}}};
  std::map<NodeId, int> counts = CalculateReferenceCounts({1}, adj);
  EXPECT_THAT(counts, ElementsAre(Pair(1, 1), Pair(2, 1), Pair(3, 2)));
}

TEST(TreeTraversalUtilTest, DeepLinearChainNoStackOverflow) {
  // 1 -> 2 -> 3 -> ... -> 10000
  AdjacencyMap adj;
  for (uint32_t i = 1; i < 10000; ++i) {
    adj[i].push_back(i + 1);
  }
  std::map<NodeId, int> counts = CalculateReferenceCounts({1}, adj);
  EXPECT_EQ(10000u, counts.size());
  EXPECT_EQ(1, counts.at(1));
  EXPECT_EQ(1, counts.at(5000));
  EXPECT_EQ(1, counts.at(10000));
}

TEST(TreeTraversalUtilTest, DisconnectedComponent) {
  // Root 1 -> 2
  // Disconnected 3 -> 4
  AdjacencyMap adj = {{1, {2}}, {3, {4}}};
  std::map<NodeId, int> counts = CalculateReferenceCounts({1}, adj);
  EXPECT_THAT(counts, ElementsAre(Pair(1, 1), Pair(2, 1), Pair(4, 1)));
}

TEST(TreeTraversalUtilTest, ReviewerBypassCycleWithCrossEdge) {
  // Page (3): /Contents 4, /Resources 10
  // Stream (4): /Dummy 10
  // Resources (10): /Im0 4
  // Adjacency: 3 -> 4, 10; 4 -> 10; 10 -> 4.
  // With simple DFS, exploring 3 -> 4 -> 10 skips 10 -> 4 as an ancestor cycle,
  // marks 10 globally visited, and subsequent 3 -> 10 misses the path 3 -> 10
  // -> 4, falsely keeping count(4) == 1. With dominator tree analysis, neither
  // 4 nor 10 dominates the other, so both edges count and both reach 2.
  AdjacencyMap adj = {{3, {4, 10}}, {4, {10}}, {10, {4}}};
  std::map<NodeId, int> counts = CalculateReferenceCounts({3}, adj);
  EXPECT_THAT(counts, ElementsAre(Pair(3, 1), Pair(4, 2), Pair(10, 2)));
}

TEST(TreeTraversalUtilTest, MultiRootCycleDoesNotMaskSecondRoot) {
  // Roots: {20, 1} (e.g. inline trailer with /A 20 0 R before /Root 1 0 R).
  // 20 -> 1 -> 2 -> {3, 5}, with both 3 -> 20 and 5 -> 20.
  // Even though DFS from root 20 visits root 1, virtual root has a direct edge
  // to 1, so 20 does not dominate 1, 2, 3, or 5.
  AdjacencyMap adj = {
      {20, {1}}, {1, {2}}, {2, {3, 5}}, {3, {20}}, {5, {20}},
  };
  std::map<NodeId, int> counts = CalculateReferenceCounts({20, 1}, adj);
  EXPECT_THAT(counts, ElementsAre(Pair(1, 2), Pair(2, 1), Pair(3, 1),
                                  Pair(5, 1), Pair(20, 3)));
}

TEST(TreeTraversalUtilTest, MultiRootCrossTreePathCompression) {
  // Roots: {1, 2}.
  // 1 -> 3, 2 -> 4 -> 3, and 3 -> 1.
  // Path 2 -> 4 -> 3 reaches 3 without passing through 1, so 1 does not
  // dominate 3 and edge 3 -> 1 must count toward node 1.
  AdjacencyMap adj = {{1, {3}}, {2, {4}}, {3, {1}}, {4, {3}}};
  std::map<NodeId, int> counts = CalculateReferenceCounts({1, 2}, adj);
  EXPECT_THAT(counts,
              ElementsAre(Pair(1, 2), Pair(2, 1), Pair(3, 2), Pair(4, 1)));
}

}  // namespace pdfium
