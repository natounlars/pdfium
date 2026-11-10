// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/gc/stack_vector.h"

#include <utility>

#include "core/fxcrt/observed_ptr.h"
#include "fxjs/gc/heap.h"
#include "testing/fxgc_unittest.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "v8/include/cppgc/allocation.h"
#include "v8/include/cppgc/garbage-collected.h"
#include "v8/include/cppgc/persistent.h"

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

class StackVectorUnitTest : public FXGCUnitTest {
 public:
  StackVectorUnitTest() = default;
  ~StackVectorUnitTest() override = default;

  ObservableGCedObject* CreateObject() {
    return cppgc::MakeGarbageCollected<ObservableGCedObject>(
        heap()->GetAllocationHandle());
  }
};

TEST_F(StackVectorUnitTest, Empty) {
  static_assert(sizeof(StackVector<int>) == 2 * sizeof(void*));
  StackVector<int> vec;
  EXPECT_TRUE(vec.empty());
  EXPECT_EQ(0u, vec.size());
  EXPECT_EQ(0u, vec.capacity());
  EXPECT_EQ(nullptr, vec.data());
}

TEST_F(StackVectorUnitTest, BasicOperations) {
  StackVector<int> vec(heap()->GetAllocationHandle());
  EXPECT_TRUE(vec.empty());

  vec.push_back(10);
  vec.push_back(20);
  vec.emplace_back(30);

  EXPECT_FALSE(vec.empty());
  EXPECT_EQ(3u, vec.size());
  EXPECT_GE(vec.capacity(), 3u);
  EXPECT_EQ(10, vec[0]);
  EXPECT_EQ(20, vec[1]);
  EXPECT_EQ(30, vec[2]);
  EXPECT_EQ(10, vec.front());
  EXPECT_EQ(30, vec.back());

  vec.pop_back();
  EXPECT_EQ(2u, vec.size());
  EXPECT_EQ(20, vec.back());

  vec.clear();
  EXPECT_TRUE(vec.empty());
  EXPECT_EQ(0u, vec.size());
}

TEST_F(StackVectorUnitTest, ReserveAndResize) {
  StackVector<int> vec(heap()->GetAllocationHandle());
  vec.reserve(100);
  EXPECT_GE(vec.capacity(), 100u);
  EXPECT_EQ(0u, vec.size());

  vec.resize(5, 42);
  EXPECT_EQ(5u, vec.size());
  for (size_t i = 0; i < 5; ++i) {
    EXPECT_EQ(42, vec[i]);
  }

  vec.resize(2);
  EXPECT_EQ(2u, vec.size());
  EXPECT_EQ(42, vec[0]);
  EXPECT_EQ(42, vec[1]);
}

TEST_F(StackVectorUnitTest, CopyAndMove) {
  StackVector<int> vec(heap()->GetAllocationHandle());
  vec.push_back(1);
  vec.push_back(2);

  StackVector<int> copied(vec);
  EXPECT_EQ(2u, copied.size());
  EXPECT_EQ(1, copied[0]);
  EXPECT_EQ(2, copied[1]);

  StackVector<int> moved(std::move(vec));
  EXPECT_EQ(2u, moved.size());
  EXPECT_EQ(1, moved[0]);
  EXPECT_EQ(2, moved[1]);
  EXPECT_EQ(0u, vec.size());
}

TEST_F(StackVectorUnitTest, BackingKeepsObjectsAlive) {
  cppgc::Persistent<StackVectorBacking<cppgc::Member<ObservableGCedObject>>>
      backing =
          StackVectorBacking<cppgc::Member<ObservableGCedObject>>::Create(
              heap()->GetAllocationHandle(), 2);

  ObservableGCedObject* obj1 = CreateObject();
  ObservableGCedObject* obj2 = CreateObject();
  ObservedPtr<ObservableGCedObject> observer1(obj1);
  ObservedPtr<ObservableGCedObject> observer2(obj2);

  backing->capacity_span()[0] = obj1;
  backing->capacity_span()[1] = obj2;
  backing->set_size(2);

  obj1 = nullptr;
  obj2 = nullptr;

  FXGC_ForceGarbageCollection(heap());
  EXPECT_TRUE(observer1);
  EXPECT_TRUE(observer2);

  backing.Clear();
  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(observer1);
  EXPECT_FALSE(observer2);
}

TEST_F(StackVectorUnitTest, StackAllocationRootsBacking) {
  ObservedPtr<ObservableGCedObject> observer;
  {
    StackVector<ObservableGCedObject> vec(heap()->GetAllocationHandle());
    ObservableGCedObject* obj = CreateObject();
    observer.Reset(obj);
    vec.push_back(obj);
    obj = nullptr;

    heap()->GetStandaloneHeap()->ForceGarbageCollectionSlow(
        "Testing", "Test", cppgc::Heap::StackState::kMayContainHeapPointers);
    EXPECT_TRUE(observer);
  }

  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(observer);
}

TEST_F(StackVectorUnitTest, Erase) {
  StackVector<int> vec(heap()->GetAllocationHandle());
  vec.push_back(10);
  vec.push_back(20);
  vec.push_back(30);

  vec.erase(1);
  EXPECT_EQ(2u, vec.size());
  EXPECT_EQ(10, vec[0]);
  EXPECT_EQ(30, vec[1]);

  vec.erase(vec.begin());
  EXPECT_EQ(1u, vec.size());
  EXPECT_EQ(30, vec[0]);
}

using StackVectorDeathTest = FXGCUnitTest;

TEST_F(StackVectorDeathTest, EmptyIndex) {
  StackVector<int> vec;
  EXPECT_DEATH(vec[0] += 1, "");
}

TEST_F(StackVectorDeathTest, EmptyFront) {
  StackVector<int> vec;
  EXPECT_DEATH(vec.front() += 1, "");
}

TEST_F(StackVectorDeathTest, EmptyBack) {
  StackVector<int> vec;
  EXPECT_DEATH(vec.back() += 1, "");
}

TEST_F(StackVectorDeathTest, EmptyPopBack) {
  StackVector<int> vec;
  EXPECT_DEATH(vec.pop_back(), "");
}

TEST_F(StackVectorDeathTest, OutOfBoundsIndex) {
  StackVector<int> vec(heap()->GetAllocationHandle());
  vec.push_back(1);
  vec.push_back(2);
  EXPECT_DEATH(vec[2] += 1, "");
}

TEST_F(StackVectorDeathTest, EraseOutOfBoundsIndex) {
  StackVector<int> vec(heap()->GetAllocationHandle());
  vec.push_back(1);
  EXPECT_DEATH(vec.erase(1), "");
}

TEST_F(StackVectorDeathTest, EraseOutOfBoundsIterator) {
  StackVector<int> vec(heap()->GetAllocationHandle());
  vec.push_back(1);
  EXPECT_DEATH(vec.erase(vec.end()), "");
}
