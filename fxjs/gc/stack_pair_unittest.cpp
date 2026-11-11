// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/gc/stack_pair.h"

#include <stdint.h>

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

class StackPairUnitTest : public FXGCUnitTest {
 public:
  StackPairUnitTest() = default;
  ~StackPairUnitTest() override = default;

  ObservableGCedObject* CreateObject() {
    return cppgc::MakeGarbageCollected<ObservableGCedObject>(
        heap()->GetAllocationHandle());
  }
};

TEST_F(StackPairUnitTest, Basic) {
  StackPair<int, int> pair(10, 20);
  EXPECT_EQ(10, pair.first);
  EXPECT_EQ(20, pair.second);

  auto [a, b] = pair;
  EXPECT_EQ(10, a);
  EXPECT_EQ(20, b);
}

TEST_F(StackPairUnitTest, GCedMembersKeptAlive) {
  ObservedPtr<ObservableGCedObject> first_observer;
  ObservedPtr<ObservableGCedObject> second_observer;
  {
    ObservableGCedObject* obj1 = CreateObject();
    ObservableGCedObject* obj2 = CreateObject();
    first_observer.Reset(obj1);
    second_observer.Reset(obj2);

    StackPair<ObservableGCedObject, ObservableGCedObject> pair(obj1, obj2);
    obj1 = nullptr;
    obj2 = nullptr;

    heap()->GetStandaloneHeap()->ForceGarbageCollectionSlow(
        "Testing", "Test", cppgc::Heap::StackState::kMayContainHeapPointers);
    EXPECT_TRUE(first_observer);
    EXPECT_TRUE(second_observer);
  }

  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(first_observer);
  EXPECT_FALSE(second_observer);
}

TEST_F(StackPairUnitTest, AllocatorPropagation) {
  using SetPair =
      StackPair<StackSet<ObservableGCedObject>, StackSet<ObservableGCedObject>>;

  ObservedPtr<ObservableGCedObject> first_observer;
  ObservedPtr<ObservableGCedObject> second_observer;
  {
    SetPair pair(heap()->GetAllocationHandle());
    ObservableGCedObject* obj1 = CreateObject();
    ObservableGCedObject* obj2 = CreateObject();
    first_observer.Reset(obj1);
    second_observer.Reset(obj2);

    pair.first.insert(obj1);
    pair.second.insert(obj2);
    obj1 = nullptr;
    obj2 = nullptr;

    EXPECT_EQ(1u, pair.first.size());
    EXPECT_EQ(1u, pair.second.size());

    heap()->GetStandaloneHeap()->ForceGarbageCollectionSlow(
        "Testing", "Test", cppgc::Heap::StackState::kMayContainHeapPointers);
    EXPECT_TRUE(first_observer);
    EXPECT_TRUE(second_observer);
  }

  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(first_observer);
  EXPECT_FALSE(second_observer);
}
