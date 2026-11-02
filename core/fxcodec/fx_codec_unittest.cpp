// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/fx_codec.h"

#include <stdint.h>

#include <array>

#include "core/fxcrt/span.h"
#include "core/fxcrt/span_util.h"
#include "core/fxge/dib/fx_dib.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace fxcodec {

TEST(FxCodecTest, RGBToBGR) {
  static constexpr std::array<FX_RGB_STRUCT<uint8_t>, 4> kSrc = {{
      {1, 2, 3},
      {10, 20, 30},
      {100, 150, 200},
      {255, 128, 64},
  }};
  std::array<FX_BGR_STRUCT<uint8_t>, 4> dst = {};
  RGBToBGR(dst, kSrc);

  EXPECT_EQ(3, dst[0].blue);
  EXPECT_EQ(2, dst[0].green);
  EXPECT_EQ(1, dst[0].red);

  EXPECT_EQ(30, dst[1].blue);
  EXPECT_EQ(20, dst[1].green);
  EXPECT_EQ(10, dst[1].red);

  EXPECT_EQ(200, dst[2].blue);
  EXPECT_EQ(150, dst[2].green);
  EXPECT_EQ(100, dst[2].red);

  EXPECT_EQ(64, dst[3].blue);
  EXPECT_EQ(128, dst[3].green);
  EXPECT_EQ(255, dst[3].red);
}

TEST(FxCodecTest, RGBToBGRInPlace) {
  std::array<FX_RGB_STRUCT<uint8_t>, 2> buffer = {{
      {1, 2, 3},
      {10, 20, 30},
  }};
  auto dst =
      fxcrt::reinterpret_span<FX_BGR_STRUCT<uint8_t>>(pdfium::span(buffer));
  RGBToBGR(dst, buffer);

  EXPECT_EQ(3, dst[0].blue);
  EXPECT_EQ(2, dst[0].green);
  EXPECT_EQ(1, dst[0].red);

  EXPECT_EQ(30, dst[1].blue);
  EXPECT_EQ(20, dst[1].green);
  EXPECT_EQ(10, dst[1].red);
}

TEST(FxCodecTest, BGRToRGB) {
  static constexpr std::array<FX_BGR_STRUCT<uint8_t>, 4> kSrc = {{
      {3, 2, 1},
      {30, 20, 10},
      {200, 150, 100},
      {64, 128, 255},
  }};
  std::array<FX_RGB_STRUCT<uint8_t>, 4> dst = {};
  RGBToBGR(dst, kSrc);

  EXPECT_EQ(1, dst[0].red);
  EXPECT_EQ(2, dst[0].green);
  EXPECT_EQ(3, dst[0].blue);

  EXPECT_EQ(10, dst[1].red);
  EXPECT_EQ(20, dst[1].green);
  EXPECT_EQ(30, dst[1].blue);

  EXPECT_EQ(100, dst[2].red);
  EXPECT_EQ(150, dst[2].green);
  EXPECT_EQ(200, dst[2].blue);

  EXPECT_EQ(255, dst[3].red);
  EXPECT_EQ(128, dst[3].green);
  EXPECT_EQ(64, dst[3].blue);
}

TEST(FxCodecTest, RGBAToBGR) {
  static constexpr std::array<FX_RGBA_STRUCT<uint8_t>, 4> kSrc = {{
      {1, 2, 3, 255},
      {10, 20, 30, 0},
      {100, 150, 200, 128},
      {255, 128, 64, 42},
  }};
  std::array<FX_BGR_STRUCT<uint8_t>, 4> dst = {};
  RGBAToBGR(dst, kSrc);

  EXPECT_EQ(3, dst[0].blue);
  EXPECT_EQ(2, dst[0].green);
  EXPECT_EQ(1, dst[0].red);

  EXPECT_EQ(30, dst[1].blue);
  EXPECT_EQ(20, dst[1].green);
  EXPECT_EQ(10, dst[1].red);

  EXPECT_EQ(200, dst[2].blue);
  EXPECT_EQ(150, dst[2].green);
  EXPECT_EQ(100, dst[2].red);

  EXPECT_EQ(64, dst[3].blue);
  EXPECT_EQ(128, dst[3].green);
  EXPECT_EQ(255, dst[3].red);
}

TEST(FxCodecTest, BGRAToRGB) {
  static constexpr std::array<FX_BGRA_STRUCT<uint8_t>, 4> kSrc = {{
      {3, 2, 1, 255},
      {30, 20, 10, 0},
      {200, 150, 100, 128},
      {64, 128, 255, 42},
  }};
  std::array<FX_RGB_STRUCT<uint8_t>, 4> dst = {};
  RGBAToBGR(dst, kSrc);

  EXPECT_EQ(1, dst[0].red);
  EXPECT_EQ(2, dst[0].green);
  EXPECT_EQ(3, dst[0].blue);

  EXPECT_EQ(10, dst[1].red);
  EXPECT_EQ(20, dst[1].green);
  EXPECT_EQ(30, dst[1].blue);

  EXPECT_EQ(100, dst[2].red);
  EXPECT_EQ(150, dst[2].green);
  EXPECT_EQ(200, dst[2].blue);

  EXPECT_EQ(255, dst[3].red);
  EXPECT_EQ(128, dst[3].green);
  EXPECT_EQ(64, dst[3].blue);
}

}  // namespace fxcodec
