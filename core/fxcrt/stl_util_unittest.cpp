// Copyright 2024 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcrt/stl_util.h"

#include <stdint.h>

#include <algorithm>
#include <array>
#include <vector>

#include "core/fxcrt/span.h"
#include "testing/gtest/include/gtest/gtest.h"

TEST(fxcrt, FillCArray) {
  uint32_t buf[4];
  std::ranges::fill(buf, 0x01020304u);
  for (const auto b : buf) {
    EXPECT_EQ(b, 0x01020304u);
  }
}

TEST(fxcrt, FillStdArray) {
  std::array<uint16_t, 10> buf;
  std::ranges::fill(buf, 0x0102u);
  for (const auto b : buf) {
    EXPECT_EQ(b, 0x0102u);
  }
}

TEST(fxcrt, FillStdVector) {
  std::vector<uint8_t> buf(15);
  std::ranges::fill(buf, 0x32u);
  for (const auto b : buf) {
    EXPECT_EQ(b, 0x32u);
  }
}

TEST(fxcrt, FillSpan) {
  float buf[12];
  auto buf_span = pdfium::span(buf);
  std::ranges::fill(buf_span, 123.0f);
  for (const auto b : buf) {
    EXPECT_EQ(b, 123.0f);
  }
}

TEST(fxcrt, CopyCArray) {
  uint32_t dst[4];
  {
    uint32_t buf[4];
    std::ranges::fill(buf, 0x01020304u);
    fxcrt::Copy(buf, dst);
  }
  for (const auto b : dst) {
    EXPECT_EQ(b, 0x01020304u);
  }
}

TEST(fxcrt, CopyStdArray) {
  uint16_t dst[10];
  {
    std::array<uint16_t, 10> buf;
    std::ranges::fill(buf, 0x0102u);
    fxcrt::Copy(buf, dst);
  }
  for (const auto b : dst) {
    EXPECT_EQ(b, 0x0102u);
  }
}

TEST(fxcrt, CopyStdVector) {
  uint8_t dst[15];
  {
    std::vector<uint8_t> buf(15);
    std::ranges::fill(buf, 0x32u);
    fxcrt::Copy(buf, dst);
  }
  for (const auto b : dst) {
    EXPECT_EQ(b, 0x32u);
  }
}

TEST(fxcrt, CopySpan) {
  float dst[12];
  {
    float buf[12];
    auto buf_span = pdfium::span(buf);
    std::ranges::fill(buf_span, 123.0f);
    fxcrt::Copy(buf_span, dst);
  }
  for (const auto b : dst) {
    EXPECT_EQ(b, 123.0f);
  }
}

TEST(fxcrt, ToVectorFromSpan) {
  static constexpr uint8_t kData[] = {1, 2, 3, 4};
  pdfium::span<const uint8_t> span(kData);
  std::vector<uint8_t> vec = ToVector(span);
  ASSERT_EQ(4u, vec.size());
  EXPECT_EQ(1, vec[0]);
  EXPECT_EQ(2, vec[1]);
  EXPECT_EQ(3, vec[2]);
  EXPECT_EQ(4, vec[3]);
}

TEST(fxcrt, ToVectorFromEmptySpan) {
  pdfium::span<const int> span;
  std::vector<int> vec = ToVector(span);
  EXPECT_TRUE(vec.empty());
}

TEST(fxcrt, ToVectorFromArray) {
  std::array<int, 3> arr = {10, 20, 30};
  std::vector<int> vec = ToVector(arr);
  ASSERT_EQ(3u, vec.size());
  EXPECT_EQ(10, vec[0]);
  EXPECT_EQ(20, vec[1]);
  EXPECT_EQ(30, vec[2]);
}

TEST(fxcrt, ToVectorWithExplicitType) {
  static constexpr uint16_t kData[] = {10, 20, 30};
  pdfium::span<const uint16_t> span(kData);
  std::vector<uint32_t> vec = ToVector<uint32_t>(span);
  ASSERT_EQ(3u, vec.size());
  EXPECT_EQ(10u, vec[0]);
  EXPECT_EQ(20u, vec[1]);
  EXPECT_EQ(30u, vec[2]);
}
