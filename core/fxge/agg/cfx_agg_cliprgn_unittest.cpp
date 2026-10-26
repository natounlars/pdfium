// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/agg/cfx_agg_cliprgn.h"

#include <stdint.h>

#include <utility>

#include "core/fxcrt/fx_coordinates.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/dib/fx_dib.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

RetainPtr<CFX_DIBitmap> CreateMask(int width, int height, uint8_t fill_val) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  if (!bitmap->Create(width, height, FXDIB_Format::k8bppMask)) {
    return nullptr;
  }
  for (int row = 0; row < height; ++row) {
    auto scan = bitmap->GetWritableScanline(row);
    for (int col = 0; col < width; ++col) {
      scan[col] = fill_val;
    }
  }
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
      scan[col] = static_cast<uint8_t>((row * 13 + col * 7) % 256);
    }
  }
  return bitmap;
}

}  // namespace

TEST(CFX_AggClipRgnTest, EmptyClip) {
  CFX_AggClipRgn clip(100, 100);
  EXPECT_EQ(clip.GetBox(), FX_RECT(0, 0, 100, 100));
  EXPECT_FALSE(clip.GetMask());

  clip.IntersectRect(FX_RECT(200, 200, 300, 300));
  EXPECT_TRUE(clip.GetBox().IsEmpty());
  EXPECT_FALSE(clip.GetMask());

  auto mask = CreateMask(50, 50, 255);
  clip.IntersectMask(0, 0, mask);
  EXPECT_TRUE(clip.GetBox().IsEmpty());
  EXPECT_FALSE(clip.GetMask());
}

TEST(CFX_AggClipRgnTest, InitialMaskMatchingBox) {
  CFX_AggClipRgn clip(50, 50);
  auto mask = CreateMask(50, 50, 128);
  clip.IntersectMask(0, 0, mask);

  EXPECT_EQ(clip.GetBox(), FX_RECT(0, 0, 50, 50));
  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(clip.GetMask(), mask);
  EXPECT_EQ(clip.GetMask()->GetScanline(0)[0], 128);
}

TEST(CFX_AggClipRgnTest, InitialMaskSubBox) {
  CFX_AggClipRgn clip(100, 100);
  auto mask = CreateMask(50, 50, 200);
  clip.IntersectMask(20, 30, mask);

  EXPECT_EQ(clip.GetBox(), FX_RECT(20, 30, 70, 80));
  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(clip.GetMask()->GetWidth(), 50);
  EXPECT_EQ(clip.GetMask()->GetHeight(), 50);
  EXPECT_EQ(clip.GetMask()->GetScanline(0)[0], 200);
}

TEST(CFX_AggClipRgnTest, InPlaceMaskIntersection) {
  CFX_AggClipRgn clip(32, 32);
  auto mask1 = CreateMask(32, 32, 200);
  clip.IntersectMask(0, 0, std::move(mask1));

  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(clip.GetMask()->GetScanline(0)[0], 200);
  const CFX_DIBitmap* initial_mask_ptr = clip.GetMask().Get();

  auto mask2 = CreateMask(32, 32, 100);
  clip.IntersectMask(0, 0, mask2);

  // 200 * 100 / 255 = 78, and mask buffer reused in-place.
  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(clip.GetMask().Get(), initial_mask_ptr);
  for (int row = 0; row < 32; ++row) {
    auto scan = clip.GetMask()->GetScanline(row);
    for (int col = 0; col < 32; ++col) {
      EXPECT_EQ(scan[col], 78);
    }
  }
}

TEST(CFX_AggClipRgnTest, CopyOnWritePreserved) {
  CFX_AggClipRgn clip(32, 32);
  auto mask1 = CreateMask(32, 32, 255);
  clip.IntersectMask(0, 0, mask1);

  // Copy clip (simulating SaveState).
  CFX_AggClipRgn saved_clip = clip;
  EXPECT_FALSE(clip.GetMask()->HasOneRef());

  auto mask2 = CreateMask(32, 32, 128);
  clip.IntersectMask(0, 0, mask2);

  // The saved clip must not be modified.
  ASSERT_TRUE(saved_clip.GetMask());
  EXPECT_EQ(saved_clip.GetMask()->GetScanline(0)[0], 255);

  // The modified clip must have the multiplied result.
  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(clip.GetMask()->GetScanline(0)[0], 128);
  EXPECT_NE(clip.GetMask(), saved_clip.GetMask());
}

TEST(CFX_AggClipRgnTest, ShrinkingMaskIntersection) {
  CFX_AggClipRgn clip(100, 100);
  auto mask1 = CreateMask(100, 100, 200);
  clip.IntersectMask(0, 0, mask1);

  auto mask2 = CreateMask(40, 40, 100);
  clip.IntersectMask(10, 10, mask2);

  EXPECT_EQ(clip.GetBox(), FX_RECT(10, 10, 50, 50));
  ASSERT_TRUE(clip.GetMask());
  EXPECT_EQ(clip.GetMask()->GetWidth(), 40);
  EXPECT_EQ(clip.GetMask()->GetHeight(), 40);

  // 200 * 100 / 255 = 78.
  for (int row = 0; row < 40; ++row) {
    auto scan = clip.GetMask()->GetScanline(row);
    for (int col = 0; col < 40; ++col) {
      EXPECT_EQ(scan[col], 78);
    }
  }
}

TEST(CFX_AggClipRgnTest, VaryingWidthAlignmentAndGradient) {
  // Test widths around SIMD boundary sizes (1, 7, 15, 16, 17, 31, 32, 33, 63,
  // 64, 65).
  const int kTestWidths[] = {1, 7, 15, 16, 17, 31, 32, 33, 63, 64, 65};

  for (int width : kTestWidths) {
    CFX_AggClipRgn clip(width, 4);
    auto mask1 = CreateGradientMask(width, 4);
    clip.IntersectMask(0, 0, mask1);

    auto mask2 = CreateMask(width, 4, 180);
    clip.IntersectMask(0, 0, mask2);

    ASSERT_TRUE(clip.GetMask());
    for (int row = 0; row < 4; ++row) {
      auto scan1 = mask1->GetScanline(row);
      auto scan_result = clip.GetMask()->GetScanline(row);
      for (int col = 0; col < width; ++col) {
        uint8_t expected = (static_cast<uint32_t>(scan1[col]) * 180) / 255;
        EXPECT_EQ(scan_result[col], expected)
            << "Mismatch at width=" << width << " row=" << row
            << " col=" << col;
      }
    }
  }
}
