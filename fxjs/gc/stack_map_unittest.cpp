// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/gc/stack_map.h"

#include <stdint.h>

#include <utility>
#include <vector>

#include "core/fxcrt/observed_ptr.h"
#include "fxjs/gc/heap.h"
#include "fxjs/gc/stack_set.h"
#include "testing/fxgc_unittest.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "v8/include/cppgc/allocation.h"
#include "v8/include/cppgc/garbage-collected.h"

namespace {

class ObservableGCedObject
    : public cppgc::GarbageCollected<ObservableGCedObject>,
      public Observable {
 public:
  CONSTRUCT_VIA_MAKE_GARBAGE_COLLECTED;

  void Trace(cppgc::Visitor* visitor) const {}

 private:
  ObservableGCedObject() = default;
};

}  // namespace

class StackMapUnitTest : public FXGCUnitTest {
 public:
  StackMapUnitTest() = default;
  ~StackMapUnitTest() override = default;

  ObservableGCedObject* CreateObject() {
    return cppgc::MakeGarbageCollected<ObservableGCedObject>(
        heap()->GetAllocationHandle());
  }
};

TEST_F(StackMapUnitTest, Empty) {
  StackMap<int, int> map;
  EXPECT_TRUE(map.empty());
  EXPECT_EQ(0u, map.size());
  EXPECT_EQ(0u, map.capacity());
  EXPECT_EQ(map.begin(), map.end());
}

TEST_F(StackMapUnitTest, BasicOperations) {
  StackMap<int, int> map(heap()->GetAllocationHandle());
  EXPECT_TRUE(map.empty());

  map.insert_or_assign(30, 300);
  map.insert_or_assign(10, 100);
  map.insert_or_assign(20, 200);

  EXPECT_EQ(3u, map.size());

  // Elements must be in sorted order by key: 10, 20, 30.
  std::vector<std::pair<int, int>> entries;
  for (const auto& entry : map) {
    entries.push_back({entry.first, entry.second});
  }
  EXPECT_EQ((std::vector<std::pair<int, int>>{{10, 100}, {20, 200}, {30, 300}}),
            entries);

  EXPECT_TRUE(map.contains(10));
  EXPECT_TRUE(map.contains(20));
  EXPECT_TRUE(map.contains(30));
  EXPECT_FALSE(map.contains(40));

  auto it = map.find(20);
  ASSERT_NE(it, map.end());
  EXPECT_EQ(200, it->second);

  EXPECT_EQ(1u, map.erase(20));
  EXPECT_EQ(2u, map.size());
  EXPECT_FALSE(map.contains(20));
}

TEST_F(StackMapUnitTest, OperatorBracket) {
  StackMap<int, int> map(heap()->GetAllocationHandle());
  map[1] = 10;
  map[2] = 20;
  map[1] = 100;

  EXPECT_EQ(2u, map.size());
  EXPECT_EQ(100, map[1]);
  EXPECT_EQ(20, map[2]);
}

TEST_F(StackMapUnitTest, StructuredBinding) {
  StackMap<int, int> map(heap()->GetAllocationHandle());
  map[1] = 10;
  map[2] = 20;

  int sum_keys = 0;
  int sum_values = 0;
  for (auto& [key, value] : map) {
    sum_keys += key;
    sum_values += value;
  }
  EXPECT_EQ(3, sum_keys);
  EXPECT_EQ(30, sum_values);
}

TEST_F(StackMapUnitTest, NestedContainersWithAllocatorPropagation) {
  using InnerSet = StackSet<ObservableGCedObject>;
  using NestedMap = StackMap<uint32_t, InnerSet>;

  ObservedPtr<ObservableGCedObject> observer;
  {
    NestedMap map(heap()->GetAllocationHandle());
    ObservableGCedObject* obj = CreateObject();
    observer.Reset(obj);

    map[42].insert(obj);
    obj = nullptr;

    EXPECT_EQ(1u, map.size());
    EXPECT_EQ(1u, map[42].size());

    heap()->GetStandaloneHeap()->ForceGarbageCollectionSlow(
        "Testing", "Test", cppgc::Heap::StackState::kMayContainHeapPointers);
    EXPECT_TRUE(observer);
  }

  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(observer);
}

TEST_F(StackMapUnitTest, NestedPairMapHierarchy) {
  using NodeSet = StackSet<ObservableGCedObject>;
  using NodeSetPair = std::pair<NodeSet, NodeSet>;
  using NodeSetPairMap = StackMap<uint32_t, NodeSetPair>;
  using NodeSetPairMapMap = StackMap<ObservableGCedObject, NodeSetPairMap>;

  ObservedPtr<ObservableGCedObject> key_observer;
  ObservedPtr<ObservableGCedObject> first_observer;
  ObservedPtr<ObservableGCedObject> second_observer;
  {
    NodeSetPairMapMap hierarchy(heap()->GetAllocationHandle());
    ObservableGCedObject* key = CreateObject();
    ObservableGCedObject* obj1 = CreateObject();
    ObservableGCedObject* obj2 = CreateObject();

    key_observer.Reset(key);
    first_observer.Reset(obj1);
    second_observer.Reset(obj2);

    hierarchy[key][100].first.insert(obj1);
    hierarchy[key][100].second.insert(obj2);

    key = nullptr;
    obj1 = nullptr;
    obj2 = nullptr;

    EXPECT_EQ(1u, hierarchy.size());
    EXPECT_EQ(1u, hierarchy.begin()->second.size());
    EXPECT_EQ(1u, hierarchy.begin()->second[100].first.size());
    EXPECT_EQ(1u, hierarchy.begin()->second[100].second.size());

    heap()->GetStandaloneHeap()->ForceGarbageCollectionSlow(
        "Testing", "Test", cppgc::Heap::StackState::kMayContainHeapPointers);
    EXPECT_TRUE(key_observer);
    EXPECT_TRUE(first_observer);
    EXPECT_TRUE(second_observer);
  }

  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(key_observer);
  EXPECT_FALSE(first_observer);
  EXPECT_FALSE(second_observer);
}

TEST_F(StackMapUnitTest, StackAllocationRootsGCedObjects) {
  ObservedPtr<ObservableGCedObject> key_observer;
  ObservedPtr<ObservableGCedObject> val_observer;
  {
    StackMap<ObservableGCedObject, ObservableGCedObject> map(
        heap()->GetAllocationHandle());
    ObservableGCedObject* key_obj = CreateObject();
    ObservableGCedObject* val_obj = CreateObject();
    key_observer.Reset(key_obj);
    val_observer.Reset(val_obj);

    map[key_obj] = val_obj;
    key_obj = nullptr;
    val_obj = nullptr;

    heap()->GetStandaloneHeap()->ForceGarbageCollectionSlow(
        "Testing", "Test", cppgc::Heap::StackState::kMayContainHeapPointers);
    EXPECT_TRUE(key_observer);
    EXPECT_TRUE(val_observer);
  }

  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(key_observer);
  EXPECT_FALSE(val_observer);
}

using StackMapDeathTest = FXGCUnitTest;

TEST_F(StackMapDeathTest, EraseOutOfBoundsIterator) {
  StackMap<int, int> map;
  EXPECT_DEATH(map.erase(map.end()), "");
}
