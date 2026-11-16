// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/dib/cfx_dibitmap.h"

#include <stdint.h>

#include <vector>

#include "core/fxcrt/fx_coordinates.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/cfx_dibitmap_hwy.h"
#include "core/fxge/dib/fx_dib.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

using ::testing::ElementsAre;

// Boundary widths spanning the SSE4/AVX2/AVX-512 lane counts (4/8/16) plus
// their one-off neighbours, the empty row, and a long run.
constexpr size_t kSimdWidths[] = {0,  1,  2,  3,  4,  5,  6,  7,  8,   9,  15,
                                  16, 17, 31, 32, 33, 63, 64, 65, 100, 257};

void ExpectBgraEq(const FX_BGRA_STRUCT<uint8_t>& want,
                  const FX_BGRA_STRUCT<uint8_t>& got,
                  size_t width,
                  size_t i) {
  EXPECT_EQ(want.blue, got.blue) << "width " << width << " pixel " << i;
  EXPECT_EQ(want.green, got.green) << "width " << width << " pixel " << i;
  EXPECT_EQ(want.red, got.red) << "width " << width << " pixel " << i;
  EXPECT_EQ(want.alpha, got.alpha) << "width " << width << " pixel " << i;
}

std::vector<FX_BGRA_STRUCT<uint8_t>> MakeBgraRow(size_t width) {
  std::vector<FX_BGRA_STRUCT<uint8_t>> row(width);
  for (size_t i = 0; i < width; ++i) {
    row[i] = {.blue = static_cast<uint8_t>(i * 7 + 1),
              .green = static_cast<uint8_t>(i * 13 + 2),
              .red = static_cast<uint8_t>(i * 29 + 3),
              .alpha = static_cast<uint8_t>(i)};  // cycles all 256 alphas
  }
  return row;
}

}  // namespace

TEST(CFXDIBitmapTest, Create) {
  auto pBitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  EXPECT_FALSE(pBitmap->Create(400, 300, FXDIB_Format::kInvalid));

  pBitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  EXPECT_TRUE(pBitmap->Create(400, 300, FXDIB_Format::k1bppRgb));
}

TEST(CFXDIBitmapTest, CalculatePitchAndSizeGood) {
  // Simple case with no provided pitch.
  std::optional<CFX_DIBitmap::PitchAndSize> result =
      CFX_DIBitmap::CalculatePitchAndSize(100, 200, FXDIB_Format::kBgra, 0);
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(400u, result.value().pitch);
  EXPECT_EQ(80000u, result.value().size);

  // Simple case with no provided pitch and different format.
  result =
      CFX_DIBitmap::CalculatePitchAndSize(100, 200, FXDIB_Format::k8bppRgb, 0);
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(100u, result.value().pitch);
  EXPECT_EQ(20000u, result.value().size);

  // Simple case with provided pitch matching width * bpp.
  result =
      CFX_DIBitmap::CalculatePitchAndSize(100, 200, FXDIB_Format::kBgra, 400);
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(400u, result.value().pitch);
  EXPECT_EQ(80000u, result.value().size);

  // Simple case with provided pitch, where pitch exceeds width * bpp.
  result =
      CFX_DIBitmap::CalculatePitchAndSize(100, 200, FXDIB_Format::kBgra, 455);
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(455u, result.value().pitch);
  EXPECT_EQ(91000u, result.value().size);
}

TEST(CFXDIBitmapTest, CalculatePitchAndSizeBad) {
  // Bad width / height.
  static const CFX_Size kBadDimensions[] = {
      {0, 0},   {-1, -1}, {-1, 0},   {0, -1},
      {0, 200}, {100, 0}, {-1, 200}, {100, -1},
  };
  for (const auto& dimension : kBadDimensions) {
    EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(
        dimension.width, dimension.height, FXDIB_Format::kBgra, 0));
    EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(
        dimension.width, dimension.height, FXDIB_Format::kBgra, 1));
  }

  // Bad format.
  EXPECT_FALSE(
      CFX_DIBitmap::CalculatePitchAndSize(100, 200, FXDIB_Format::kInvalid, 0));
  EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(
      100, 200, FXDIB_Format::kInvalid, 800));

  // Width too wide for claimed pitch.
  EXPECT_FALSE(
      CFX_DIBitmap::CalculatePitchAndSize(101, 200, FXDIB_Format::kBgra, 400));

  // Overflow cases with calculated pitch.
  EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(1073747000, 1,
                                                   FXDIB_Format::kBgra, 0));
  EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(1048576, 1024,
                                                   FXDIB_Format::kBgra, 0));
  EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(4194304, 1024,
                                                   FXDIB_Format::k8bppRgb, 0));

  // Overflow cases with provided pitch.
  EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(
      2147484000u, 1, FXDIB_Format::kBgra, 2147484000u));
  EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(
      1048576, 1024, FXDIB_Format::kBgra, 4194304));
  EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(
      4194304, 1024, FXDIB_Format::k8bppRgb, 4194304));
}

TEST(CFXDIBitmapTest, CalculatePitchAndSizeBoundary) {
  // Test boundary condition for pitch overflow.
  std::optional<CFX_DIBitmap::PitchAndSize> result =
      CFX_DIBitmap::CalculatePitchAndSize(536870911, 4, FXDIB_Format::k8bppRgb,
                                          0);
  ASSERT_TRUE(result);
  EXPECT_EQ(536870912u, result.value().pitch);
  EXPECT_EQ(2147483648u, result.value().size);
  EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(536870912, 4,
                                                   FXDIB_Format::k8bppRgb, 0));

  // Test boundary condition for size overflow.
  result = CFX_DIBitmap::CalculatePitchAndSize(68174084, 63,
                                               FXDIB_Format::k8bppRgb, 0);
  ASSERT_TRUE(result);
  EXPECT_EQ(68174084u, result.value().pitch);
  EXPECT_EQ(4294967292u, result.value().size);
  EXPECT_FALSE(CFX_DIBitmap::CalculatePitchAndSize(68174085, 63,
                                                   FXDIB_Format::k8bppRgb, 0));
}

TEST(CFXDIBitmapTest, GetScanlineAsWith24Bpp) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(3, 3, FXDIB_Format::kBgr));
  EXPECT_EQ(3, bitmap->GetWidth());
  EXPECT_EQ(12u, bitmap->GetPitch());

  EXPECT_EQ(36u, bitmap->GetBuffer().size());
  EXPECT_EQ(12u, bitmap->GetScanline(0).size());
  EXPECT_EQ(3u, bitmap->GetScanlineAs<FX_BGR_STRUCT<uint8_t>>(0).size());

  EXPECT_EQ(36u, bitmap->GetWritableBuffer().size());
  EXPECT_EQ(12u, bitmap->GetWritableScanline(0).size());
  EXPECT_EQ(3u,
            bitmap->GetWritableScanlineAs<FX_BGR_STRUCT<uint8_t>>(0).size());
}

#if defined(PDF_USE_SKIA)
TEST(CFXDIBitmapTest, UnPreMultiplyFromPreMultiplied) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(1, 1, FXDIB_Format::kBgraPremul));
  EXPECT_TRUE(bitmap->IsPremultiplied());
  FXARGB_SetDIB(bitmap->GetWritableBuffer().first<4u>(), 0x7f'7f'7f'7f);

  bitmap->UnPreMultiply();
  EXPECT_FALSE(bitmap->IsPremultiplied());
  EXPECT_THAT(bitmap->GetBuffer(), ElementsAre(0xff, 0xff, 0xff, 0x7f));
}

TEST(CFXDIBitmapTest, UnPreMultiplyFromUnPreMultiplied) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(1, 1, FXDIB_Format::kBgra));
  EXPECT_FALSE(bitmap->IsPremultiplied());
  FXARGB_SetDIB(bitmap->GetWritableBuffer().first<4u>(), 0x7f'ff'ff'ff);

  bitmap->UnPreMultiply();
  EXPECT_FALSE(bitmap->IsPremultiplied());
  EXPECT_THAT(bitmap->GetBuffer(), ElementsAre(0xff, 0xff, 0xff, 0x7f));
}

TEST(CFXDIBitmapTest, PreMultiplyFromUnPreMultiplied) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(1, 1, FXDIB_Format::kBgra));
  EXPECT_FALSE(bitmap->IsPremultiplied());
  FXARGB_SetDIB(bitmap->GetWritableBuffer().first<4u>(), 0x7f'ff'ff'ff);

  bitmap->PreMultiply();
  EXPECT_TRUE(bitmap->IsPremultiplied());
  EXPECT_THAT(bitmap->GetBuffer(), ElementsAre(0x7f, 0x7f, 0x7f, 0x7f));
}

TEST(CFXDIBitmapTest, PreMultiplyFromPreMultiplied) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(1, 1, FXDIB_Format::kBgraPremul));
  EXPECT_TRUE(bitmap->IsPremultiplied());
  FXARGB_SetDIB(bitmap->GetWritableBuffer().first<4u>(), 0x7f'7f'7f'7f);

  bitmap->PreMultiply();
  EXPECT_TRUE(bitmap->IsPremultiplied());
  EXPECT_THAT(bitmap->GetBuffer(), ElementsAre(0x7f, 0x7f, 0x7f, 0x7f));
}
#endif  // defined(PDF_USE_SKIA)

TEST(CFXDIBitmapTest, ConvertFormatBgrToBgra) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(2, 1, FXDIB_Format::kBgr));
  auto bgr_row = bitmap->GetWritableScanlineAs<FX_BGR_STRUCT<uint8_t>>(0);
  bgr_row[0] = {11, 22, 33};
  bgr_row[1] = {44, 55, 66};

  ASSERT_TRUE(bitmap->ConvertFormat(FXDIB_Format::kBgra));
  ASSERT_EQ(2, bitmap->GetWidth());
  ASSERT_EQ(1, bitmap->GetHeight());
  EXPECT_EQ(FXDIB_Format::kBgra, bitmap->GetFormat());
  auto bgra_row = bitmap->GetScanlineAs<FX_BGRA_STRUCT<uint8_t>>(0);
  EXPECT_EQ(11u, bgra_row[0].blue);
  EXPECT_EQ(22u, bgra_row[0].green);
  EXPECT_EQ(33u, bgra_row[0].red);
  EXPECT_EQ(255u, bgra_row[0].alpha);
  EXPECT_EQ(44u, bgra_row[1].blue);
  EXPECT_EQ(55u, bgra_row[1].green);
  EXPECT_EQ(66u, bgra_row[1].red);
  EXPECT_EQ(255u, bgra_row[1].alpha);
}

TEST(CFXDIBitmapTest, MultiplyAlphaMaskFromBgrx) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(2, 1, FXDIB_Format::kBgrx));
  auto row = bitmap->GetWritableScanlineAs<FX_BGRA_STRUCT<uint8_t>>(0);
  row[0] = {10, 20, 30, 0};
  row[1] = {40, 50, 60, 0};

  auto mask = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(mask->Create(2, 1, FXDIB_Format::k8bppMask));
  auto mask_row = mask->GetWritableScanline(0);
  mask_row[0] = 0x12;
  mask_row[1] = 0x34;

  ASSERT_TRUE(bitmap->MultiplyAlphaMask(mask));
  ASSERT_EQ(2, bitmap->GetWidth());
  ASSERT_EQ(1, bitmap->GetHeight());
  EXPECT_EQ(FXDIB_Format::kBgra, bitmap->GetFormat());
  auto out_row = bitmap->GetScanlineAs<FX_BGRA_STRUCT<uint8_t>>(0);
  EXPECT_EQ(10u, out_row[0].blue);
  EXPECT_EQ(20u, out_row[0].green);
  EXPECT_EQ(30u, out_row[0].red);
  EXPECT_EQ(0x12u, out_row[0].alpha);
  EXPECT_EQ(40u, out_row[1].blue);
  EXPECT_EQ(50u, out_row[1].green);
  EXPECT_EQ(60u, out_row[1].red);
  EXPECT_EQ(0x34u, out_row[1].alpha);
}

// Vector body + sub-vector tail: SIMD matches the scalar alpha * f / 255
// across lane-count boundaries and every constant alpha factor.
TEST(CFXDIBitmapTest, MultiplyAlphaSimdMatchesScalar) {
  for (size_t width : kSimdWidths) {
    const std::vector<FX_BGRA_STRUCT<uint8_t>> src = MakeBgraRow(width);
    for (int factor = 0; factor <= 255; ++factor) {
      std::vector<FX_BGRA_STRUCT<uint8_t>> work = src;
      MultiplyAlphaSimd(work, factor);
      for (size_t i = 0; i < width; ++i) {
        FX_BGRA_STRUCT<uint8_t> want = src[i];
        want.alpha = static_cast<uint8_t>(src[i].alpha * factor / 255);
        ExpectBgraEq(want, work[i], width, i);
      }
    }
  }
}

// Same, for the per-pixel mask variant alpha * mask / 255.
TEST(CFXDIBitmapTest, MultiplyAlphaMaskSimdMatchesScalar) {
  for (size_t width : kSimdWidths) {
    const std::vector<FX_BGRA_STRUCT<uint8_t>> src = MakeBgraRow(width);
    std::vector<uint8_t> mask(width);
    for (size_t i = 0; i < width; ++i) {
      mask[i] = static_cast<uint8_t>(i * 37 + 11);  // varied mask bytes
    }
    std::vector<FX_BGRA_STRUCT<uint8_t>> work = src;
    MultiplyAlphaMaskSimd(work, mask);
    for (size_t i = 0; i < width; ++i) {
      FX_BGRA_STRUCT<uint8_t> want = src[i];
      want.alpha = static_cast<uint8_t>(src[i].alpha * mask[i] / 255);
      ExpectBgraEq(want, work[i], width, i);
    }
  }
}

// Exhaustive value coverage: every (alpha, factor) and (alpha, mask) pair.
TEST(CFXDIBitmapTest, MultiplyAlphaSimdAllValues) {
  constexpr size_t kWidth = 256;  // alpha == pixel index
  const std::vector<FX_BGRA_STRUCT<uint8_t>> src = MakeBgraRow(kWidth);
  for (int factor = 0; factor <= 255; ++factor) {
    std::vector<FX_BGRA_STRUCT<uint8_t>> work = src;
    MultiplyAlphaSimd(work, factor);
    for (size_t i = 0; i < kWidth; ++i) {
      const uint8_t want = static_cast<uint8_t>(i * factor / 255);
      EXPECT_EQ(want, work[i].alpha) << "alpha " << i << " factor " << factor;
    }
  }
}

TEST(CFXDIBitmapTest, MultiplyAlphaMaskSimdAllValues) {
  constexpr size_t kWidth = 256;  // alpha == pixel index
  const std::vector<FX_BGRA_STRUCT<uint8_t>> src = MakeBgraRow(kWidth);
  for (int m = 0; m <= 255; ++m) {
    const std::vector<uint8_t> mask(kWidth, static_cast<uint8_t>(m));
    std::vector<FX_BGRA_STRUCT<uint8_t>> work = src;
    MultiplyAlphaMaskSimd(work, mask);
    for (size_t i = 0; i < kWidth; ++i) {
      const uint8_t want = static_cast<uint8_t>(i * m / 255);
      EXPECT_EQ(want, work[i].alpha) << "alpha " << i << " mask " << m;
    }
  }
}

// End-to-end through the public API: MultiplyAlpha(float) on a multi-row kBgra
// bitmap drives the SIMD per-row path, incl. the float -> int(alpha * 255)
// conversion and BGR preservation. The direct-kernel tests above cover a single
// 1-D row; MultiplyAlphaMaskFromBgrx covers only the kBgrx (alpha = mask)
// branch, not this one.
TEST(CFXDIBitmapTest, MultiplyAlphaOnBgra) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(3, 2, FXDIB_Format::kBgra));
  auto row0 = bitmap->GetWritableScanlineAs<FX_BGRA_STRUCT<uint8_t>>(0);
  row0[0] = {10, 20, 30, 255};
  row0[1] = {11, 21, 31, 200};
  row0[2] = {12, 22, 32, 100};
  auto row1 = bitmap->GetWritableScanlineAs<FX_BGRA_STRUCT<uint8_t>>(1);
  row1[0] = {13, 23, 33, 128};
  row1[1] = {14, 24, 34, 64};
  row1[2] = {15, 25, 35, 0};

  ASSERT_TRUE(bitmap->MultiplyAlpha(0.5f));  // bitmap_alpha = int(127.5) = 127

  EXPECT_EQ(FXDIB_Format::kBgra, bitmap->GetFormat());
  auto out0 = bitmap->GetScanlineAs<FX_BGRA_STRUCT<uint8_t>>(0);
  EXPECT_EQ(127u, out0[0].alpha);  // 255 * 127 / 255
  EXPECT_EQ(99u, out0[1].alpha);   // 200 * 127 / 255
  EXPECT_EQ(49u, out0[2].alpha);   // 100 * 127 / 255
  auto out1 = bitmap->GetScanlineAs<FX_BGRA_STRUCT<uint8_t>>(1);
  EXPECT_EQ(63u, out1[0].alpha);  // 128 * 127 / 255
  EXPECT_EQ(31u, out1[1].alpha);  // 64 * 127 / 255
  EXPECT_EQ(0u, out1[2].alpha);   // 0 * 127 / 255
  // BGR untouched.
  EXPECT_EQ(10u, out0[0].blue);
  EXPECT_EQ(20u, out0[0].green);
  EXPECT_EQ(30u, out0[0].red);
  EXPECT_EQ(15u, out1[2].blue);
  EXPECT_EQ(25u, out1[2].green);
  EXPECT_EQ(35u, out1[2].red);
}

// End-to-end through the public API: MultiplyAlphaMask on a multi-row kBgra
// bitmap drives the SIMD per-row path (alpha <- alpha * mask / 255). Original
// alpha matters here (unlike the kBgrx branch, which replaces alpha with mask),
// so this pins the actual multiply, not the fast-path copy.
TEST(CFXDIBitmapTest, MultiplyAlphaMaskOnBgra) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(3, 2, FXDIB_Format::kBgra));
  auto row0 = bitmap->GetWritableScanlineAs<FX_BGRA_STRUCT<uint8_t>>(0);
  row0[0] = {10, 20, 30, 255};
  row0[1] = {11, 21, 31, 128};
  row0[2] = {12, 22, 32, 64};
  auto row1 = bitmap->GetWritableScanlineAs<FX_BGRA_STRUCT<uint8_t>>(1);
  row1[0] = {13, 23, 33, 200};
  row1[1] = {14, 24, 34, 100};
  row1[2] = {15, 25, 35, 50};

  auto mask = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(mask->Create(3, 2, FXDIB_Format::k8bppMask));
  auto m0 = mask->GetWritableScanline(0);
  m0[0] = 255;
  m0[1] = 255;
  m0[2] = 128;
  auto m1 = mask->GetWritableScanline(1);
  m1[0] = 0;
  m1[1] = 127;
  m1[2] = 255;

  ASSERT_TRUE(bitmap->MultiplyAlphaMask(mask));

  EXPECT_EQ(FXDIB_Format::kBgra, bitmap->GetFormat());
  auto out0 = bitmap->GetScanlineAs<FX_BGRA_STRUCT<uint8_t>>(0);
  EXPECT_EQ(255u, out0[0].alpha);  // 255 * 255 / 255
  EXPECT_EQ(128u, out0[1].alpha);  // 128 * 255 / 255
  EXPECT_EQ(32u, out0[2].alpha);   // 64 * 128 / 255
  auto out1 = bitmap->GetScanlineAs<FX_BGRA_STRUCT<uint8_t>>(1);
  EXPECT_EQ(0u, out1[0].alpha);   // 200 * 0 / 255
  EXPECT_EQ(49u, out1[1].alpha);  // 100 * 127 / 255
  EXPECT_EQ(50u, out1[2].alpha);  // 50 * 255 / 255
  // BGR untouched.
  EXPECT_EQ(15u, out1[2].blue);
  EXPECT_EQ(25u, out1[2].green);
  EXPECT_EQ(35u, out1[2].red);
}
