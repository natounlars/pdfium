// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcrt/try_cast.h"

#include <stddef.h>
#include <stdint.h>

#include <limits>
#include <optional>

#include "testing/gtest/include/gtest/gtest.h"

namespace pdfium {

TEST(TryCastTest, Constexpr) {
  static_assert(try_cast<uint8_t>(255) == 255);
  static_assert(!try_cast<uint8_t>(256).has_value());
  static_assert(!try_cast<uint8_t>(-1).has_value());
}

TEST(TryCastTest, IntegralNarrowing) {
  EXPECT_EQ(try_cast<int>(static_cast<size_t>(0)), 0);
  EXPECT_EQ(try_cast<int>(static_cast<size_t>(42)), 42);
  EXPECT_EQ(try_cast<int>(std::numeric_limits<size_t>::max()), std::nullopt);
  EXPECT_EQ(try_cast<size_t>(-1), std::nullopt);
  EXPECT_EQ(try_cast<size_t>(123), 123u);

  EXPECT_EQ(try_cast<int32_t>(INT64_C(0x7fffffff)), 0x7fffffff);
  EXPECT_EQ(try_cast<int32_t>(INT64_C(0x80000000)), std::nullopt);
  EXPECT_EQ(try_cast<int32_t>(INT64_C(-0x80000001)), std::nullopt);
  EXPECT_EQ(try_cast<int64_t>(UINT64_C(0x8000000000000000)), std::nullopt);
}

TEST(TryCastTest, StrictNumeric) {
  EXPECT_EQ(try_cast<uint8_t>(SizeT(42u)), 42u);
  EXPECT_EQ(try_cast<uint8_t>(SizeT(300u)), std::nullopt);
}

TEST(TryCastTest, FloatingPoint) {
  EXPECT_EQ(try_cast<int>(42.5), 42);
  EXPECT_EQ(try_cast<int>(std::numeric_limits<double>::max()), std::nullopt);
  EXPECT_EQ(try_cast<int>(std::numeric_limits<double>::infinity()),
            std::nullopt);
  EXPECT_EQ(try_cast<int>(-std::numeric_limits<double>::infinity()),
            std::nullopt);
  EXPECT_EQ(try_cast<int>(std::numeric_limits<double>::quiet_NaN()),
            std::nullopt);
}

}  // namespace pdfium
