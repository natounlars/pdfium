// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/gc/stack_set.h"

#include <vector>

#include "core/fxcrt/containers/contains.h"
#include "core/fxcrt/observed_ptr.h"
#include "fxjs/gc/heap.h"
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

class StackSetUnitTest : public FXGCUnitTest {
 public:
  StackSetUnitTest() = default;
  ~StackSetUnitTest() override = default;

  ObservableGCedObject* CreateObject() {
    return cppgc::MakeGarbageCollected<ObservableGCedObject>(
        heap()->GetAllocationHandle());
  }
};

TEST_F(StackSetUnitTest, Empty) {
  StackSet<int> set;
  EXPECT_TRUE(set.empty());
  EXPECT_EQ(0u, set.size());
  EXPECT_EQ(0u, set.capacity());
  EXPECT_EQ(set.begin(), set.end());
}

TEST_F(StackSetUnitTest, BasicOperations) {
  StackSet<int> set(heap()->GetAllocationHandle());
  EXPECT_TRUE(set.empty());

  auto [it1, inserted1] = set.insert(30);
  EXPECT_TRUE(inserted1);
  EXPECT_EQ(30, *it1);

  auto [it2, inserted2] = set.insert(10);
  EXPECT_TRUE(inserted2);
  EXPECT_EQ(10, *it2);

  auto [it3, inserted3] = set.insert(20);
  EXPECT_TRUE(inserted3);
  EXPECT_EQ(20, *it3);

  EXPECT_EQ(3u, set.size());

  // Elements must be in sorted order: 10, 20, 30.
  std::vector<int> values(set.begin(), set.end());
  EXPECT_EQ((std::vector<int>{10, 20, 30}), values);

  EXPECT_TRUE(set.contains(10));
  EXPECT_TRUE(set.contains(20));
  EXPECT_TRUE(set.contains(30));
  EXPECT_FALSE(set.contains(40));

  EXPECT_EQ(1u, set.count(20));
  EXPECT_EQ(0u, set.count(40));

  EXPECT_TRUE(pdfium::Contains(set, 20));
  EXPECT_FALSE(pdfium::Contains(set, 40));

  EXPECT_EQ(1u, set.erase(20));
  EXPECT_EQ(2u, set.size());
  EXPECT_FALSE(set.contains(20));

  EXPECT_EQ(0u, set.erase(20));
  EXPECT_EQ(2u, set.size());
}

TEST_F(StackSetUnitTest, DuplicateInsertion) {
  StackSet<int> set(heap()->GetAllocationHandle());
  EXPECT_TRUE(set.insert(10).second);
  EXPECT_FALSE(set.insert(10).second);
  EXPECT_EQ(1u, set.size());
}

TEST_F(StackSetUnitTest, StackAllocationRootsGCedObjects) {
  ObservedPtr<ObservableGCedObject> observer1;
  ObservedPtr<ObservableGCedObject> observer2;
  {
    StackSet<ObservableGCedObject> set(heap()->GetAllocationHandle());
    ObservableGCedObject* obj1 = CreateObject();
    ObservableGCedObject* obj2 = CreateObject();
    observer1.Reset(obj1);
    observer2.Reset(obj2);

    set.insert(obj1);
    set.insert(obj2);
    obj1 = nullptr;
    obj2 = nullptr;

    heap()->GetStandaloneHeap()->ForceGarbageCollectionSlow(
        "Testing", "Test", cppgc::Heap::StackState::kMayContainHeapPointers);
    EXPECT_TRUE(observer1);
    EXPECT_TRUE(observer2);
  }

  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(observer1);
  EXPECT_FALSE(observer2);
}

using StackSetDeathTest = FXGCUnitTest;

TEST_F(StackSetDeathTest, EraseOutOfBoundsIterator) {
  StackSet<int> set;
  EXPECT_DEATH(set.erase(set.end()), "");
}
