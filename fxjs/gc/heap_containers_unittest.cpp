// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/gc/heap_vector.h"

#include <stdint.h>

#include <vector>

#include "core/fxcrt/observed_ptr.h"
#include "fxjs/gc/heap.h"
#include "fxjs/gc/heap_map.h"
#include "fxjs/gc/heap_set.h"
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

class HeapContainerHolder : public cppgc::GarbageCollected<HeapContainerHolder> {
 public:
  explicit HeapContainerHolder(cppgc::AllocationHandle& handle)
      : vec(handle), set(handle), map(handle) {}

  void Trace(cppgc::Visitor* visitor) const {
    visitor->Trace(vec);
    visitor->Trace(set);
    visitor->Trace(map);
  }

  fxgc::HeapVector<ObservableGCedObject> vec;
  fxgc::HeapSet<ObservableGCedObject> set;
  fxgc::HeapMap<uint32_t, ObservableGCedObject> map;
};

}  // namespace

class HeapContainersUnitTest : public FXGCUnitTest {
 public:
  HeapContainersUnitTest() = default;
  ~HeapContainersUnitTest() override = default;

  ObservableGCedObject* CreateObject() {
    return cppgc::MakeGarbageCollected<ObservableGCedObject>(
        heap()->GetAllocationHandle());
  }
};

TEST_F(HeapContainersUnitTest, HeapVectorBasic) {
  fxgc::HeapVector<ObservableGCedObject> vec(heap()->GetAllocationHandle());
  EXPECT_TRUE(vec.empty());
  EXPECT_EQ(0u, vec.size());

  ObservableGCedObject* obj1 = CreateObject();
  ObservableGCedObject* obj2 = CreateObject();
  ObservableGCedObject* obj3 = CreateObject();

  vec.push_back(obj1);
  vec.push_back(obj2);
  vec.push_back(obj3);

  EXPECT_FALSE(vec.empty());
  EXPECT_EQ(3u, vec.size());
  EXPECT_EQ(obj1, vec[0]);
  EXPECT_EQ(obj2, vec[1]);
  EXPECT_EQ(obj3, vec[2]);

  vec.pop_back();
  EXPECT_EQ(2u, vec.size());
  EXPECT_EQ(obj2, vec.back());

  vec.clear();
  EXPECT_TRUE(vec.empty());
  EXPECT_EQ(0u, vec.size());
}

TEST_F(HeapContainersUnitTest, HeapVectorGC) {
  cppgc::Persistent<HeapContainerHolder> holder =
      cppgc::MakeGarbageCollected<HeapContainerHolder>(
          heap()->GetAllocationHandle(), heap()->GetAllocationHandle());

  ObservableGCedObject* obj1 = CreateObject();
  ObservableGCedObject* obj2 = CreateObject();
  ObservedPtr<ObservableGCedObject> observer1(obj1);
  ObservedPtr<ObservableGCedObject> observer2(obj2);

  holder->vec.push_back(obj1);
  holder->vec.push_back(obj2);

  obj1 = nullptr;
  obj2 = nullptr;

  FXGC_ForceGarbageCollection(heap());
  EXPECT_TRUE(observer1);
  EXPECT_TRUE(observer2);

  holder->vec.clear();
  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(observer1);
  EXPECT_FALSE(observer2);
}

TEST_F(HeapContainersUnitTest, HeapSetBasic) {
  fxgc::HeapSet<ObservableGCedObject> set(heap()->GetAllocationHandle());
  EXPECT_TRUE(set.empty());
  EXPECT_EQ(0u, set.size());

  ObservableGCedObject* obj1 = CreateObject();
  ObservableGCedObject* obj2 = CreateObject();
  ObservableGCedObject* obj3 = CreateObject();

  auto [it1, inserted1] = set.insert(obj1);
  EXPECT_TRUE(inserted1);
  EXPECT_EQ(1u, set.size());
  EXPECT_TRUE(set.contains(obj1));

  auto [it1_again, inserted1_again] = set.insert(obj1);
  EXPECT_FALSE(inserted1_again);
  EXPECT_EQ(1u, set.size());

  set.insert(obj2);
  set.insert(obj3);
  EXPECT_EQ(3u, set.size());
  EXPECT_TRUE(set.contains(obj2));
  EXPECT_TRUE(set.contains(obj3));

  EXPECT_EQ(1u, set.erase(obj2));
  EXPECT_EQ(2u, set.size());
  EXPECT_FALSE(set.contains(obj2));
  EXPECT_TRUE(set.contains(obj1));
  EXPECT_TRUE(set.contains(obj3));

  set.clear();
  EXPECT_TRUE(set.empty());
  EXPECT_EQ(0u, set.size());
}

TEST_F(HeapContainersUnitTest, HeapSetGC) {
  cppgc::Persistent<HeapContainerHolder> holder =
      cppgc::MakeGarbageCollected<HeapContainerHolder>(
          heap()->GetAllocationHandle(), heap()->GetAllocationHandle());

  ObservableGCedObject* obj1 = CreateObject();
  ObservableGCedObject* obj2 = CreateObject();
  ObservedPtr<ObservableGCedObject> observer1(obj1);
  ObservedPtr<ObservableGCedObject> observer2(obj2);

  holder->set.insert(obj1);
  holder->set.insert(obj2);

  obj1 = nullptr;
  obj2 = nullptr;

  FXGC_ForceGarbageCollection(heap());
  EXPECT_TRUE(observer1);
  EXPECT_TRUE(observer2);

  holder->set.clear();
  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(observer1);
  EXPECT_FALSE(observer2);
}

TEST_F(HeapContainersUnitTest, HeapMapBasic) {
  fxgc::HeapMap<uint32_t, ObservableGCedObject> map(heap()->GetAllocationHandle());
  EXPECT_TRUE(map.empty());
  EXPECT_EQ(0u, map.size());

  ObservableGCedObject* obj1 = CreateObject();
  ObservableGCedObject* obj2 = CreateObject();
  ObservableGCedObject* obj3 = CreateObject();

  map[10] = obj1;
  map[5] = obj2;
  map[20] = obj3;

  EXPECT_EQ(3u, map.size());
  EXPECT_TRUE(map.contains(10));
  EXPECT_TRUE(map.contains(5));
  EXPECT_TRUE(map.contains(20));
  EXPECT_FALSE(map.contains(15));

  EXPECT_EQ(obj1, map[10]);
  EXPECT_EQ(obj2, map[5]);
  EXPECT_EQ(obj3, map[20]);

  // Test in-order iteration.
  std::vector<uint32_t> keys;
  for (auto it : map) {
    keys.push_back(it.key);
  }
  EXPECT_EQ((std::vector<uint32_t>{5, 10, 20}), keys);

  EXPECT_EQ(1u, map.erase(10));
  EXPECT_EQ(2u, map.size());
  EXPECT_FALSE(map.contains(10));

  map.clear();
  EXPECT_TRUE(map.empty());
  EXPECT_EQ(0u, map.size());
}

TEST_F(HeapContainersUnitTest, HeapMapGC) {
  cppgc::Persistent<HeapContainerHolder> holder =
      cppgc::MakeGarbageCollected<HeapContainerHolder>(
          heap()->GetAllocationHandle(), heap()->GetAllocationHandle());

  ObservableGCedObject* obj1 = CreateObject();
  ObservableGCedObject* obj2 = CreateObject();
  ObservedPtr<ObservableGCedObject> observer1(obj1);
  ObservedPtr<ObservableGCedObject> observer2(obj2);

  holder->map[1] = obj1;
  holder->map[2] = obj2;

  obj1 = nullptr;
  obj2 = nullptr;

  FXGC_ForceGarbageCollection(heap());
  EXPECT_TRUE(observer1);
  EXPECT_TRUE(observer2);

  holder->map.clear();
  FXGC_ForceGarbageCollection(heap());
  EXPECT_FALSE(observer1);
  EXPECT_FALSE(observer2);
}
