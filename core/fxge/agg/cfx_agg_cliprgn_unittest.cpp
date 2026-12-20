// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/agg/cfx_agg_cliprgn.h"

#include <stdint.h>

#include <algorithm>
#include <utility>
#include <vector>

#include "core/fxcrt/fx_coordinates.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxge/agg/cfx_agg_cliprgn_hwy.h"
#include "core/fxge/agg/cfx_agg_devicedriver.h"
#include "core/fxge/cfx_fillrenderoptions.h"
#include "core/fxge/cfx_path.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/dib/fx_dib.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "third_party/agg23/agg_pixfmt_gray.h"
#include "third_party/highway/src/hwy/targets.h"

namespace {

RetainPtr<CFX_DIBitmap> CreateMask(int width, int height, uint8_t fill_val) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  if (!bitmap->Create(width, height, FXDIB_Format::k8bppMask)) {
    return nullptr;
  }
  std::ranges::fill(bitmap->GetWritableBuffer(), fill_val);
  return bitmap;
}

RetainPtr<CFX_DIBitmap> CreateGradientMask(int width, int height) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  if (!bitmap->Create(width, height, FXDIB_Format::k8bppMask)) {
    return nullptr;
  }
  for (int row = 0; row < height; ++row) {
    auto scan = bitmap->GetWritableScanline(row);
    for (int col = 0; col < width; ++col) {
      // Give each pixel a unique value based on its row and column (for masks
      // up to 10x10) so offset bugs are caught, starting at 100 so multiplying
      // two masks and dividing by 255 does not round down to 0.
      scan[col] = static_cast<uint8_t>(100 + row * 10 + col);
    }
  }
  return bitmap;
}

}  // namespace

TEST(CFX_AggClipRgnTest, OpaqueRunsAndAntialiasedEdges) {
  auto mask = CreateMask(256, 6, 0);
  ASSERT_TRUE(mask);
  pdfium::CFX_AggDeviceDriver driver(mask, false, nullptr);
  const auto options = CFX_FillRenderOptions::WindingOptions();
  CFX_Path bounds;
  bounds.AppendRect(12, 1, 239, 6);
  ASSERT_TRUE(driver.SetClip_PathFill(bounds, nullptr, options));

  CFX_Path path;
  path.AppendRect(0, 1, 255, 2);
  path.AppendRect(0, 2, 105, 3);
  path.AppendRect(142, 2, 255, 3);
  path.AppendRect(20, 3, 35, 4);
  path.AppendRect(20.5f, 4, 230.5f, 5);
  ASSERT_TRUE(driver.SetClip_PathFill(path, nullptr, options));
  ASSERT_TRUE(driver.FillRect(FX_RECT(0, 0, 256, 6), 0xffffffff));

  auto expected = CreateMask(256, 6, 0);
  ASSERT_TRUE(expected);
  std::ranges::fill(expected->GetWritableScanline(1).subspan(12u, 227u), 255);
  std::ranges::fill(expected->GetWritableScanline(2).subspan(12u, 93u), 255);
  std::ranges::fill(expected->GetWritableScanline(2).subspan(142u, 97u), 255);
  std::ranges::fill(expected->GetWritableScanline(3).subspan(20u, 15u), 255);
  auto edge_row = expected->GetWritableScanline(4);
  std::ranges::fill(edge_row.subspan(21u, 209u), 255);
  edge_row[20] = 127;
  edge_row[230] = 127;
  EXPECT_EQ(mask->GetBuffer(), expected->GetBuffer());
}

class CFX_AggClipSpanTest : public testing::TestWithParam<int64_t> {
 public:
  void SetUp() override { hwy::SetSupportedTargetsForTest(GetParam()); }
  void TearDown() override { hwy::SetSupportedTargetsForTest(0); }
};

TEST_P(CFX_AggClipSpanTest, MatchesAggForEveryCoverageAndBackdrop) {
  constexpr size_t kPairs = 256 * 256;
  std::vector<uint8_t> covers(kPairs);
  std::vector<uint8_t> actual(kPairs);
  for (size_t i = 0; i < kPairs; ++i) {
    covers[i] = i & 255;
    actual[i] = i >> 8;
  }
  auto expected = actual;
  pdfium::agg::rendering_buffer buffer(expected.data(), kPairs, 1, kPairs);
  pdfium::agg::pixfmt_gray8 pixels(buffer);
  pixels.blend_solid_hspan(0, 0, kPairs, pdfium::agg::gray8(255),
                           covers.data());
  pdfium::BlendClipMaskSpanSimd(covers, actual);
  EXPECT_EQ(expected, actual);
}

TEST_P(CFX_AggClipSpanTest, OpaqueBlocksWithPartialEdges) {
  constexpr size_t kWidth = 257;
  std::vector<uint8_t> covers(kWidth, 255);
  covers.front() = 0;
  covers[128] = 254;
  covers.back() = 128;
  std::vector<uint8_t> actual(kWidth, 37);
  auto expected = actual;
  pdfium::agg::rendering_buffer buffer(expected.data(), kWidth, 1, kWidth);
  pdfium::agg::pixfmt_gray8 pixels(buffer);
  pixels.blend_solid_hspan(0, 0, kWidth, pdfium::agg::gray8(255),
                           covers.data());
  pdfium::BlendClipMaskSpanSimd(covers, actual);
  EXPECT_EQ(expected, actual);
}

TEST_P(CFX_AggClipSpanTest, PartialPixelInOpaqueRun) {
  constexpr size_t kWidth = 513;
  std::vector<uint8_t> covers(kWidth, 255);
  for (size_t offset = 0; offset < kWidth; ++offset) {
    SCOPED_TRACE(offset);
    covers[offset] = 0;
    std::vector<uint8_t> actual(kWidth + 2, 37);
    auto dest = pdfium::span(actual).subspan(1u, kWidth);
    pdfium::BlendClipMaskSpanSimd(covers, dest);
    auto expected = covers;
    expected[offset] = 37;
    EXPECT_EQ(dest, pdfium::span(expected));
    EXPECT_EQ(actual.front(), 37);
    EXPECT_EQ(actual.back(), 37);
    covers[offset] = 255;
  }
}

TEST_P(CFX_AggClipSpanTest, TailsAndUnalignedBuffers) {
  for (size_t width : {0u,   1u,   7u,   8u,   9u,   15u,  16u,  17u,
                       31u,  32u,  33u,  63u,  64u,  65u,  127u, 128u,
                       129u, 255u, 256u, 257u, 511u, 512u, 513u, 2613u}) {
    for (size_t offset = 0; offset < 64; ++offset) {
      SCOPED_TRACE(width);
      SCOPED_TRACE(offset);
      std::vector<uint8_t> covers(width + 64, 0x5a);
      std::vector<uint8_t> actual(width + 64, 0xa5);
      for (size_t i = 0; i < width; ++i) {
        covers[offset + i] = static_cast<uint8_t>(i * 31 + offset);
        actual[offset + i] = static_cast<uint8_t>(i * 73 + offset);
      }
      auto expected = actual;
      if (width != 0) {
        pdfium::agg::rendering_buffer buffer(
            pdfium::span(expected).subspan(offset).data(), width, 1, width);
        pdfium::agg::pixfmt_gray8 pixels(buffer);
        pixels.blend_solid_hspan(0, 0, width, pdfium::agg::gray8(255),
                                 pdfium::span(covers).subspan(offset).data());
      }
      const auto original_covers = covers;
      pdfium::BlendClipMaskSpanSimd(
          pdfium::span(covers).subspan(offset, width),
          pdfium::span(actual).subspan(offset, width));
      EXPECT_EQ(expected, actual);
      EXPECT_EQ(original_covers, covers);
    }
  }
}

INSTANTIATE_TEST_SUITE_P(AllTargets,
                         CFX_AggClipSpanTest,
                         testing::ValuesIn(hwy::SupportedAndGeneratedTargets()),
                         [](const testing::TestParamInfo<int64_t>& info) {
                           return hwy::TargetName(info.param);
                         });

// Intersecting disjoint rects produces an empty clip box, and subsequent
// IntersectMask() calls on an empty clip leave GetMask() null.
TEST(CFX_AggClipRgnTest, EmptyClip) {
  CFX_AggClipRgn clip(10, 10);
  EXPECT_EQ(FX_RECT(0, 0, 10, 10), clip.GetBox());
  EXPECT_FALSE(clip.GetMask());

  clip.IntersectRect(FX_RECT(20, 20, 30, 30));
  EXPECT_TRUE(clip.GetBox().IsEmpty());
  EXPECT_FALSE(clip.GetMask());

  auto mask = CreateMask(5, 5, 255);
  clip.IntersectMask(0, 0, mask);
  EXPECT_TRUE(clip.GetBox().IsEmpty());
  EXPECT_FALSE(clip.GetMask());
}

// When no mask exists yet and the incoming mask lies completely within
// GetBox(), IntersectMask() adopts the bitmap directly without copying.
TEST(CFX_AggClipRgnTest, InitialMaskMatchingBox) {
  CFX_AggClipRgn clip(5, 5);
  auto mask = CreateMask(5, 5, 128);
  clip.IntersectMask(0, 0, mask);

  EXPECT_EQ(FX_RECT(0, 0, 5, 5), clip.GetBox());
  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(mask, clip.GetMask());
  EXPECT_EQ(128, clip.GetMask()->GetScanline(0)[0]);
}

// When no mask exists yet and the incoming mask extends outside GetBox(),
// IntersectMask() allocates a new bitmap cropped to the intersection.
TEST(CFX_AggClipRgnTest, InitialMaskSubBox) {
  CFX_AggClipRgn clip(4, 4);
  clip.IntersectRect(FX_RECT(1, 2, 4, 4));
  auto mask = CreateGradientMask(4, 4);
  clip.IntersectMask(0, 0, mask);

  EXPECT_EQ(FX_RECT(1, 2, 4, 4), clip.GetBox());
  ASSERT_TRUE(clip.GetMask());
  EXPECT_NE(mask, clip.GetMask());
  EXPECT_EQ(3, clip.GetMask()->GetWidth());
  EXPECT_EQ(2, clip.GetMask()->GetHeight());
  for (int row = 0; row < 2; ++row) {
    auto actual_scan = clip.GetMask()->GetScanline(row);
    auto expected_scan = mask->GetScanline(row + 2);
    for (int col = 0; col < 3; ++col) {
      EXPECT_EQ(expected_scan[col + 1], actual_scan[col]);
    }
  }
}

// Intersecting two masks with identical bounds multiplies pixel values as
// (old_val * new_val) / 255.
TEST(CFX_AggClipRgnTest, MatchingBoxMaskIntersection) {
  CFX_AggClipRgn clip(4, 4);
  auto mask1 = CreateMask(4, 4, 200);
  clip.IntersectMask(0, 0, std::move(mask1));

  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(200, clip.GetMask()->GetScanline(0)[0]);

  auto mask2 = CreateMask(4, 4, 100);
  clip.IntersectMask(0, 0, mask2);

  // 200 * 100 / 255 = 78.
  ASSERT_TRUE(clip.GetMask());
  for (int row = 0; row < 4; ++row) {
    auto scan = clip.GetMask()->GetScanline(row);
    for (int col = 0; col < 4; ++col) {
      EXPECT_EQ(78, scan[col]);
    }
  }
}

// Copying a CFX_AggClipRgn shares the underlying mask bitmap, so a subsequent
// IntersectMask() call allocates a new bitmap without mutating the copy.
TEST(CFX_AggClipRgnTest, SavedClipPreserved) {
  CFX_AggClipRgn clip(4, 4);
  auto mask1 = CreateMask(4, 4, 255);
  clip.IntersectMask(0, 0, mask1);

  // Copy clip (simulating SaveState).
  CFX_AggClipRgn saved_clip = clip;

  auto mask2 = CreateMask(4, 4, 128);
  clip.IntersectMask(0, 0, mask2);

  // The saved clip must not be modified.
  ASSERT_TRUE(saved_clip.GetMask());
  EXPECT_EQ(255, saved_clip.GetMask()->GetScanline(0)[0]);

  // The modified clip must have the multiplied result.
  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(128, clip.GetMask()->GetScanline(0)[0]);
  EXPECT_NE(saved_clip.GetMask(), clip.GetMask());
}

// Intersecting partially overlapping gradient masks exercises non-zero row and
// column offsets into both the existing mask and the incoming mask.
TEST(CFX_AggClipRgnTest, ShrinkingMaskIntersection) {
  CFX_AggClipRgn clip(4, 4);
  auto mask1 = CreateGradientMask(3, 3);
  clip.IntersectMask(0, 1, mask1);

  // Overlaps (0, 1, 3, 4) with (1, 0, 4, 3) -> (1, 1, 3, 3).
  auto mask2 = CreateGradientMask(3, 3);
  clip.IntersectMask(1, 0, mask2);

  EXPECT_EQ(FX_RECT(1, 1, 3, 3), clip.GetBox());
  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(2, clip.GetMask()->GetWidth());
  EXPECT_EQ(2, clip.GetMask()->GetHeight());

  // The intersection starts at (1, 1), which is offset by col=1 in `mask1` at
  // (0, 1) and by row=1 in `mask2` at (1, 0).
  for (int row = 0; row < 2; ++row) {
    auto scan = clip.GetMask()->GetScanline(row);
    auto scan1 = mask1->GetScanline(row);
    auto scan2 = mask2->GetScanline(row + 1);
    for (int col = 0; col < 2; ++col) {
      uint8_t expected = (scan1[col + 1] * scan2[col]) / 255;
      EXPECT_EQ(expected, scan[col]);
    }
  }
}
