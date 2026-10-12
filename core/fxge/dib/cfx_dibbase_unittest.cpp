// Copyright 2020 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/dib/cfx_dibbase.h"

#include "core/fxcrt/fx_coordinates.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/dib/fx_dib.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

using ::testing::ElementsAre;

struct Input {
  CFX_Point src_top_left;
  CFX_Size src_size;
  CFX_Point dest_top_left;
  CFX_Size overlap_size;
};

struct Output {
  CFX_Point src_top_left;
  CFX_Point dest_top_left;
  CFX_Size overlap_size;
};

void RunOverlapRectTest(const CFX_DIBitmap* bitmap,
                        const Input& input,
                        const Output* expected_output) {
  // Initialize in-out parameters.
  int src_left = input.src_top_left.x;
  int src_top = input.src_top_left.y;
  int dest_left = input.dest_top_left.x;
  int dest_top = input.dest_top_left.y;
  int overlap_width = input.overlap_size.width;
  int overlap_height = input.overlap_size.height;

  bool success = bitmap->GetOverlapRect(
      dest_left, dest_top, overlap_width, overlap_height, input.src_size.width,
      input.src_size.height, src_left, src_top,
      /*pClipRgn=*/nullptr);
  if (success == !expected_output) {
    ADD_FAILURE();
    return;
  }

  if (expected_output) {
    EXPECT_EQ(expected_output->src_top_left.x, src_left);
    EXPECT_EQ(expected_output->src_top_left.y, src_top);
    EXPECT_EQ(expected_output->dest_top_left.x, dest_left);
    EXPECT_EQ(expected_output->dest_top_left.y, dest_top);
    EXPECT_EQ(expected_output->overlap_size.width, overlap_width);
    EXPECT_EQ(expected_output->overlap_size.height, overlap_height);
  }
}

}  // namespace

TEST(CFXDIBBaseTest, GetOverlapRectTrivialOverlap) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  EXPECT_TRUE(bitmap->Create(400, 300, FXDIB_Format::k1bppRgb));

  const Input kInput = {/*src_top_left=*/{0, 0}, /*src_size=*/{400, 300},
                        /*dest_top_left=*/{0, 0},
                        /*overlap_size=*/{400, 300}};
  const Output kExpectedOutput = {/*src_top_left=*/{0, 0},
                                  /*dest_top_left=*/{0, 0},
                                  /*overlap_size=*/{400, 300}};
  RunOverlapRectTest(bitmap.Get(), kInput, &kExpectedOutput);
}

TEST(CFXDIBBaseTest, GetOverlapRectOverlapNoLimit) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  EXPECT_TRUE(bitmap->Create(400, 300, FXDIB_Format::k1bppRgb));

  const Input kInput = {/*src_top_left=*/{35, 41}, /*src_size=*/{400, 300},
                        /*dest_top_left=*/{123, 137},
                        /*overlap_size=*/{200, 100}};
  const Output kExpectedOutput = {/*src_top_left=*/{35, 41},
                                  /*dest_top_left=*/{123, 137},
                                  /*overlap_size=*/{200, 100}};
  RunOverlapRectTest(bitmap.Get(), kInput, &kExpectedOutput);
}

TEST(CFXDIBBaseTest, GetOverlapRectOverlapLimitedBySource) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  EXPECT_TRUE(bitmap->Create(400, 300, FXDIB_Format::k1bppRgb));

  const Input kInput = {/*src_top_left=*/{141, 154}, /*src_size=*/{400, 300},
                        /*dest_top_left=*/{35, 41},
                        /*overlap_size=*/{270, 160}};
  const Output kExpectedOutput = {/*src_top_left=*/{141, 154},
                                  /*dest_top_left=*/{35, 41},
                                  /*overlap_size=*/{259, 146}};
  RunOverlapRectTest(bitmap.Get(), kInput, &kExpectedOutput);
}

TEST(CFXDIBBaseTest, GetOverlapRectOverlapLimitedByDestination) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  EXPECT_TRUE(bitmap->Create(400, 300, FXDIB_Format::k1bppRgb));

  const Input kInput = {/*src_top_left=*/{35, 41}, /*src_size=*/{400, 300},
                        /*dest_top_left=*/{123, 137},
                        /*overlap_size=*/{280, 170}};
  const Output kExpectedOutput = {/*src_top_left=*/{35, 41},
                                  /*dest_top_left=*/{123, 137},
                                  /*overlap_size=*/{277, 163}};
  RunOverlapRectTest(bitmap.Get(), kInput, &kExpectedOutput);
}

TEST(CFXDIBBaseTest, GetOverlapRectBadInputs) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  EXPECT_TRUE(bitmap->Create(400, 300, FXDIB_Format::k1bppRgb));

  const Input kEmptyInputs[] = {
      // Empty source rect.
      {/*src_top_left=*/{0, 0}, /*src_size=*/{0, 0},
       /*dest_top_left=*/{0, 0},
       /*overlap_size=*/{400, 300}},
      // Empty overlap size.
      {/*src_top_left=*/{0, 0}, /*src_size=*/{400, 300},
       /*dest_top_left=*/{0, 0},
       /*overlap_size=*/{0, 0}},
      // Source out of bounds on x-axis.
      {/*src_top_left=*/{-400, 0}, /*src_size=*/{400, 300},
       /*dest_top_left=*/{0, 0},
       /*overlap_size=*/{400, 300}},
  };
  for (const Input& input : kEmptyInputs) {
    RunOverlapRectTest(bitmap.Get(), input, /*expected_output=*/nullptr);
  }

  const Input kOutOfBoundInputs[] = {
      // Source out of bounds on x-axis.
      {/*src_top_left=*/{400, 0}, /*src_size=*/{400, 300},
       /*dest_top_left=*/{0, 0},
       /*overlap_size=*/{400, 300}},
      // Source out of bounds on y-axis.
      {/*src_top_left=*/{0, 300}, /*src_size=*/{400, 300},
       /*dest_top_left=*/{0, 0},
       /*overlap_size=*/{400, 300}},
      // Source out of bounds on y-axis.
      {/*src_top_left=*/{0, -300}, /*src_size=*/{400, 300},
       /*dest_top_left=*/{0, 0},
       /*overlap_size=*/{400, 300}},
      // Destination out of bounds on x-axis.
      {/*src_top_left=*/{0, 0}, /*src_size=*/{400, 300},
       /*dest_top_left=*/{-400, 0},
       /*overlap_size=*/{400, 300}},
      // Destination out of bounds on x-axis.
      {/*src_top_left=*/{0, 0}, /*src_size=*/{400, 300},
       /*dest_top_left=*/{400, 0},
       /*overlap_size=*/{400, 300}},
      // Destination out of bounds on y-axis.
      {/*src_top_left=*/{0, 0}, /*src_size=*/{400, 300},
       /*dest_top_left=*/{0, -300},
       /*overlap_size=*/{400, 300}},
      // Destination out of bounds on y-axis.
      {/*src_top_left=*/{0, 0}, /*src_size=*/{400, 300},
       /*dest_top_left=*/{0, 300},
       /*overlap_size=*/{400, 300}},
  };
  for (const Input& input : kOutOfBoundInputs) {
    RunOverlapRectTest(bitmap.Get(), input, /*expected_output=*/nullptr);
  }
}

TEST(CFXDIBBaseTest, StretchToEmpty) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(2, 3, FXDIB_Format::kBgra));

  EXPECT_FALSE(bitmap->StretchTo(0, 3, FXDIB_ResampleOptions(), nullptr));
  EXPECT_FALSE(bitmap->StretchTo(2, 0, FXDIB_ResampleOptions(), nullptr));

  constexpr FX_RECT kOutOfBoundsClip(10, 10, 20, 20);
  EXPECT_FALSE(
      bitmap->StretchTo(4, 6, FXDIB_ResampleOptions(), &kOutOfBoundsClip));
}

TEST(CFXDIBBaseTest, StretchToMaskFlipAndClip) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(2, 2, FXDIB_Format::k8bppMask));
  auto src_scan0 = bitmap->GetWritableScanline(0);
  src_scan0[0] = 0x10;
  src_scan0[1] = 0x20;
  auto src_scan1 = bitmap->GetWritableScanline(0);
  src_scan1[0] = 0x30;
  src_scan1[1] = 0x40;

  constexpr FX_RECT kClip(1, 0, 3, 2);
  RetainPtr<CFX_DIBitmap> result =
      bitmap->StretchTo(-4, 2, FXDIB_ResampleOptions(), &kClip);
  ASSERT_TRUE(result);
  ASSERT_EQ(2, result->GetWidth());
  ASSERT_EQ(2, result->GetHeight());
  EXPECT_EQ(FXDIB_Format::k8bppMask, result->GetFormat());
  EXPECT_THAT(result->GetScanline(0).first(2u), ElementsAre(0x1c, 0x14));
  EXPECT_THAT(result->GetScanline(1).first(2u), ElementsAre(0x3c, 0x34));
}

TEST(CFXDIBBaseTest, StretchToGrayscale) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(2, 2, FXDIB_Format::k8bppRgb));
  auto src_scan0 = bitmap->GetWritableScanline(0);
  src_scan0[0] = 0x10;
  src_scan0[1] = 0x20;
  auto src_scan1 = bitmap->GetWritableScanline(0);
  src_scan1[0] = 0x30;
  src_scan1[1] = 0x40;

  RetainPtr<CFX_DIBitmap> result =
      bitmap->StretchTo(4, -2, FXDIB_ResampleOptions(), nullptr);
  ASSERT_TRUE(result);
  ASSERT_EQ(4, result->GetWidth());
  ASSERT_EQ(2, result->GetHeight());
  EXPECT_EQ(FXDIB_Format::k8bppRgb, result->GetFormat());
  EXPECT_FALSE(result->HasPalette());
  EXPECT_THAT(result->GetScanline(0).first(4u),
              ElementsAre(0x30, 0x34, 0x3c, 0x40));
  EXPECT_THAT(result->GetScanline(1).first(4u),
              ElementsAre(0x10, 0x14, 0x1c, 0x20));
}

TEST(CFXDIBBaseTest, StretchToBgra) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(2, 1, FXDIB_Format::kBgra));
  auto src_scan = bitmap->GetWritableScanlineAs<uint32_t>(0);
  src_scan[0] = 0xff112233;
  src_scan[1] = 0xff445566;

  RetainPtr<CFX_DIBitmap> result =
      bitmap->StretchTo(4, 2, FXDIB_ResampleOptions(), nullptr);
  ASSERT_TRUE(result);
  ASSERT_EQ(4, result->GetWidth());
  ASSERT_EQ(2, result->GetHeight());
  EXPECT_EQ(FXDIB_Format::kBgra, result->GetFormat());
  EXPECT_THAT(result->GetScanlineAs<uint32_t>(0),
              ElementsAre(0xff112233, 0xff112233, 0xff445566, 0xff445566));
  EXPECT_THAT(result->GetScanlineAs<uint32_t>(1),
              ElementsAre(0xff112233, 0xff112233, 0xff445566, 0xff445566));
}

TEST(CFXDIBBaseTest, TransformToEmpty) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(2, 3, FXDIB_Format::kBgra));

  int left = -1;
  int top = -1;
  RetainPtr<CFX_DIBitmap> result =
      bitmap->TransformTo(CFX_Matrix(0, 0, 0, 0, 10, 20), &left, &top);
  EXPECT_FALSE(result);
  EXPECT_EQ(0, left);
  EXPECT_EQ(0, top);
}

TEST(CFXDIBBaseTest, TransformToMaskRotate90) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(2, 3, FXDIB_Format::k8bppMask));
  auto src_scan0 = bitmap->GetWritableScanline(0);
  src_scan0[0] = 0x10;
  src_scan0[1] = 0x20;
  auto src_scan1 = bitmap->GetWritableScanline(0);
  src_scan1[0] = 0x30;
  src_scan1[1] = 0x40;
  auto src_scan2 = bitmap->GetWritableScanline(0);
  src_scan2[0] = 0x50;
  src_scan2[1] = 0x60;

  int left = 0;
  int top = 0;
  RetainPtr<CFX_DIBitmap> result =
      bitmap->TransformTo(CFX_Matrix(0, 2, 3, 0, -5, 7), &left, &top);
  ASSERT_TRUE(result);
  EXPECT_EQ(-5, left);
  EXPECT_EQ(7, top);
  ASSERT_EQ(3, result->GetWidth());
  ASSERT_EQ(2, result->GetHeight());
  EXPECT_EQ(FXDIB_Format::k8bppMask, result->GetFormat());
  EXPECT_THAT(result->GetScanline(0).first(3u), ElementsAre(0x50, 0x30, 0x10));
  EXPECT_THAT(result->GetScanline(1).first(3u), ElementsAre(0x60, 0x40, 0x20));
}

TEST(CFXDIBBaseTest, TransformToBgraScaleAndTranslate) {
  auto bitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(bitmap->Create(2, 1, FXDIB_Format::kBgra));
  auto src_scan = bitmap->GetWritableScanlineAs<uint32_t>(0);
  src_scan[0] = 0xff112233;
  src_scan[1] = 0xff445566;

  int left = 0;
  int top = 0;
  RetainPtr<CFX_DIBitmap> result =
      bitmap->TransformTo(CFX_Matrix(4, 0, 0, -2, 10, 22), &left, &top);
  ASSERT_TRUE(result);
  EXPECT_EQ(10, left);
  EXPECT_EQ(20, top);
  ASSERT_EQ(4, result->GetWidth());
  ASSERT_EQ(2, result->GetHeight());
  EXPECT_EQ(FXDIB_Format::kBgra, result->GetFormat());
  EXPECT_THAT(result->GetScanlineAs<uint32_t>(0),
              ElementsAre(0xff112233, 0xff112233, 0xff445566, 0xff445566));
  EXPECT_THAT(result->GetScanlineAs<uint32_t>(1),
              ElementsAre(0xff112233, 0xff112233, 0xff445566, 0xff445566));
}
