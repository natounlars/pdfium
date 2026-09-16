// Copyright 2019 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcrt/fx_memory_wrappers.h"

#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "build/build_config.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

struct OnlyNumbers {
  int x;
  int y;
};

struct NestedDataStruct {
  OnlyNumbers numbers;
  float z;
};

struct ArrayDataStruct {
  int values[4];
  double d;
};

struct StructWithPointer {
  int x;
  int* ptr;
};

struct StructWithPointerFirst {
  void* ptr;
  int y;
};

struct StructWithNestedPointer {
  StructWithPointer inner;
  int z;
};

struct StructWithArrayOfPointers {
  int* ptrs[2];
};

struct StructWithString {
  int x;
  std::string str;
};

class NonAggregateClassWithoutException {
 public:
  NonAggregateClassWithoutException() = default;
  int x() const { return x_; }

 private:
  int x_ = 0;
};

class NonAggregateClassWithException {
 public:
  NonAggregateClassWithException(int x, int y) : x_(x), y_(y) {}
  int x() const { return x_; }
  int y() const { return y_; }

 private:
  int x_;
  int y_;
};

}  // namespace

FX_DATA_PARTITION_EXCEPTION(NonAggregateClassWithException);

static_assert(pdfium::internal::IsFXDataPartitionCompatible<int>);
static_assert(pdfium::internal::IsFXDataPartitionCompatible<float>);
static_assert(pdfium::internal::IsFXDataPartitionCompatible<OnlyNumbers>);
static_assert(pdfium::internal::IsFXDataPartitionCompatible<NestedDataStruct>);
static_assert(pdfium::internal::IsFXDataPartitionCompatible<ArrayDataStruct>);
static_assert(pdfium::internal::IsFXDataPartitionCompatible<
              NonAggregateClassWithException>);

static_assert(!pdfium::internal::IsFXDataPartitionCompatible<int*>);
static_assert(!pdfium::internal::IsFXDataPartitionCompatible<void*>);
static_assert(
    !pdfium::internal::IsFXDataPartitionCompatible<StructWithPointer>);
static_assert(
    !pdfium::internal::IsFXDataPartitionCompatible<StructWithPointerFirst>);
static_assert(
    !pdfium::internal::IsFXDataPartitionCompatible<StructWithNestedPointer>);
static_assert(
    !pdfium::internal::IsFXDataPartitionCompatible<StructWithArrayOfPointers>);
static_assert(!pdfium::internal::IsFXDataPartitionCompatible<StructWithString>);
static_assert(!pdfium::internal::IsFXDataPartitionCompatible<
              NonAggregateClassWithoutException>);

TEST(fxcrt, FxFreeDeleter) {
  std::unique_ptr<int, FxFreeDeleter> empty(nullptr);
  std::unique_ptr<int, FxFreeDeleter> thing(FX_Alloc(int, 1));
  std::unique_ptr<int, FxFreeDeleter> several(FX_Alloc(int, 100));
  EXPECT_FALSE(empty);
  EXPECT_TRUE(thing);
  EXPECT_TRUE(several);
}

TEST(fxcrt, FxAllocAllocator) {
  // Let ASAN sanity check some simple operations.
  std::vector<int, FxAllocAllocator<int>> vec;
  vec.push_back(42);
  vec.reserve(100);
  vec.resize(20);
  vec[11] = 42;

  std::vector<int, FxAllocAllocator<int>> vec2 = vec;
  vec = std::move(vec2);
  vec2.resize(0);
  vec2.push_back(42);
}

TEST(fxcrt, FxStringAllocator) {
  // Let ASAN sanity check some simple operations.
  std::basic_ostringstream<char, std::char_traits<char>,
                           FxStringAllocator<char>>
      str;
  str << 'B';
  str << "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";
  str << "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";
  str << "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";
  str << 42.0f;
}

TEST(fxcrt, FxAllocAllocatorDataStruct) {
  std::vector<OnlyNumbers, FxAllocAllocator<OnlyNumbers>> vec;
  vec.push_back({42, 73});
  EXPECT_EQ(vec.back().x, 42);
  EXPECT_EQ(vec.back().y, 73);
}

TEST(fxcrt, FxAllocAllocatorStructException) {
  std::vector<NonAggregateClassWithException,
              FxAllocAllocator<NonAggregateClassWithException>>
      vec;
  vec.emplace_back(42, 73);
  EXPECT_EQ(vec.back().x(), 42);
  EXPECT_EQ(vec.back().y(), 73);
}
