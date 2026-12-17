// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/page/cpdf_dib.h"

#include <stdint.h>

#include <array>
#include <optional>
#include <utility>

#include "core/fpdfapi/page/test_with_page_module.h"
#include "core/fpdfapi/parser/cpdf_array.h"
#include "core/fpdfapi/parser/cpdf_boolean.h"
#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_name.h"
#include "core/fpdfapi/parser/cpdf_number.h"
#include "core/fpdfapi/parser/cpdf_stream.h"
#include "core/fpdfapi/parser/cpdf_test_document.h"
#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

using CPDFDIBTest = TestWithPageModule;

// The width every test uses. Two pixels is enough to catch a wrong stride.
constexpr int kWidth = 2;

// Builds an uncompressed 2x1 DeviceRGB image XObject with the given sample
// data and loads it as a CPDF_DIB. The DIB stores 24bpp images as kBgr, so
// the scanline it returns is the default-decode translation of `data`.
RetainPtr<CPDF_DIB> LoadDeviceRgbImage(CPDF_Document* doc,
                                       int bits_per_component,
                                       DataVector<uint8_t> data) {
  auto dict = pdfium::MakeRetain<CPDF_Dictionary>();
  dict->SetNewFor<CPDF_Name>("Type", "XObject");
  dict->SetNewFor<CPDF_Name>("Subtype", "Image");
  dict->SetNewFor<CPDF_Number>("Width", kWidth);
  dict->SetNewFor<CPDF_Number>("Height", 1);
  dict->SetNewFor<CPDF_Number>("BitsPerComponent", bits_per_component);
  dict->SetNewFor<CPDF_Name>("ColorSpace", "DeviceRGB");
  auto stream =
      pdfium::MakeRetain<CPDF_Stream>(std::move(data), std::move(dict));
  auto dib = pdfium::MakeRetain<CPDF_DIB>(doc, std::move(stream));
  if (!dib->Load()) {
    return nullptr;
  }
  return dib;
}

// 10x2, 1-channel, 1-bit unsigned J2K: row 0 = 0xAC 0x80, row 1 = 0x53 0x40.
constexpr auto kJ2k1Bit10x2 = std::to_array<const uint8_t>({
    0xff, 0x4f, 0xff, 0x51, 0x00, 0x29, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x01, 0xff, 0x52, 0x00,
    0x0c, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x04, 0x04, 0x00, 0x01, 0xff,
    0x5c, 0x00, 0x04, 0x40, 0x08, 0xff, 0x64, 0x00, 0x25, 0x00, 0x01, 0x43,
    0x72, 0x65, 0x61, 0x74, 0x65, 0x64, 0x20, 0x62, 0x79, 0x20, 0x4f, 0x70,
    0x65, 0x6e, 0x4a, 0x50, 0x45, 0x47, 0x20, 0x76, 0x65, 0x72, 0x73, 0x69,
    0x6f, 0x6e, 0x20, 0x32, 0x2e, 0x35, 0x2e, 0x34, 0xff, 0x90, 0x00, 0x0a,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x14, 0x00, 0x01, 0xff, 0x93, 0xd2, 0x00,
    0x0b, 0xd6, 0xef, 0x7f, 0xff, 0xd9,
});

// 2x2, 1-channel, 8-bit unsigned J2K.
constexpr auto kJ2k8Bit2x2 = std::to_array<const uint8_t>({
    0xff, 0x4f, 0xff, 0x51, 0x00, 0x29, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x07, 0x01, 0x01, 0xff, 0x52, 0x00,
    0x0c, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x04, 0x04, 0x00, 0x01, 0xff,
    0x5c, 0x00, 0x04, 0x40, 0x40, 0xff, 0x64, 0x00, 0x25, 0x00, 0x01, 0x43,
    0x72, 0x65, 0x61, 0x74, 0x65, 0x64, 0x20, 0x62, 0x79, 0x20, 0x4f, 0x70,
    0x65, 0x6e, 0x4a, 0x50, 0x45, 0x47, 0x20, 0x76, 0x65, 0x72, 0x73, 0x69,
    0x6f, 0x6e, 0x20, 0x32, 0x2e, 0x35, 0x2e, 0x34, 0xff, 0x90, 0x00, 0x0a,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x00, 0x01, 0xff, 0x93, 0xdf, 0x80,
    0x28, 0x07, 0x70, 0x0d, 0x09, 0x17, 0xff, 0xd9,
});

// 2x2, 3-channel, 1-bit unsigned J2K.
constexpr auto kJ2k1BitRgb2x2 = std::to_array<const uint8_t>({
    0xff, 0x4f, 0xff, 0x51, 0x00, 0x2f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x01, 0x01, 0x00, 0x01, 0x01,
    0x00, 0x01, 0x01, 0xff, 0x52, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x01, 0x00,
    0x00, 0x04, 0x04, 0x00, 0x01, 0xff, 0x5c, 0x00, 0x04, 0x40, 0x08, 0xff,
    0x64, 0x00, 0x25, 0x00, 0x01, 0x43, 0x72, 0x65, 0x61, 0x74, 0x65, 0x64,
    0x20, 0x62, 0x79, 0x20, 0x4f, 0x70, 0x65, 0x6e, 0x4a, 0x50, 0x45, 0x47,
    0x20, 0x76, 0x65, 0x72, 0x73, 0x69, 0x6f, 0x6e, 0x20, 0x32, 0x2e, 0x35,
    0x2e, 0x34, 0xff, 0x90, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18,
    0x00, 0x01, 0xff, 0x93, 0xd0, 0x80, 0x0d, 0xd0, 0x80, 0x06, 0xd1, 0x00,
    0x0b, 0xdf, 0xff, 0xd9,
});

RetainPtr<CPDF_DIB> LoadJpxImageMask(CPDF_Document* doc,
                                     int width,
                                     int height,
                                     pdfium::span<const uint8_t> data,
                                     std::optional<int> bits_per_component,
                                     const char* color_space,
                                     bool invert_decode) {
  auto dict = pdfium::MakeRetain<CPDF_Dictionary>();
  dict->SetNewFor<CPDF_Name>("Type", "XObject");
  dict->SetNewFor<CPDF_Name>("Subtype", "Image");
  dict->SetNewFor<CPDF_Number>("Width", width);
  dict->SetNewFor<CPDF_Number>("Height", height);
  dict->SetNewFor<CPDF_Boolean>("ImageMask", true);
  dict->SetNewFor<CPDF_Name>("Filter", "JPXDecode");
  if (bits_per_component.has_value()) {
    dict->SetNewFor<CPDF_Number>("BitsPerComponent",
                                 bits_per_component.value());
  }
  if (color_space) {
    dict->SetNewFor<CPDF_Name>("ColorSpace", color_space);
  }
  if (invert_decode) {
    auto decode = dict->SetNewFor<CPDF_Array>("Decode");
    decode->AppendNew<CPDF_Number>(1);
    decode->AppendNew<CPDF_Number>(0);
  }
  auto stream = pdfium::MakeRetain<CPDF_Stream>(
      DataVector<uint8_t>(data.begin(), data.end()), std::move(dict));
  auto dib = pdfium::MakeRetain<CPDF_DIB>(doc, std::move(stream));
  if (!dib->Load()) {
    return nullptr;
  }
  return dib;
}

}  // namespace

// Fewer than 8 bits per component: each component is read out of the bit
// stream and scaled to 8 bits.
TEST_F(CPDFDIBTest, DefaultDecode4BitsPerComponent) {
  CPDF_TestDocument doc;
  // Two pixels of 3 components at 4 bits each: R=0x0 G=0x8 B=0xf, then
  // R=0xf G=0x0 B=0x8.
  DataVector<uint8_t> data = {0x08, 0xff, 0x08};
  RetainPtr<CPDF_DIB> dib =
      LoadDeviceRgbImage(&doc, /*bits_per_component=*/4, std::move(data));
  ASSERT_TRUE(dib);
  // Each 4-bit sample scaled by 255 / 15, stored blue, green, red.
  EXPECT_THAT(dib->GetScanline(0),
              testing::ElementsAre(0xff, 0x88, 0x00, 0x88, 0x00, 0xff));
}

// 8 bits per component is a plain RGB-to-BGR swap.
TEST_F(CPDFDIBTest, DefaultDecode8BitsPerComponent) {
  CPDF_TestDocument doc;
  DataVector<uint8_t> data = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
  RetainPtr<CPDF_DIB> dib =
      LoadDeviceRgbImage(&doc, /*bits_per_component=*/8, std::move(data));
  ASSERT_TRUE(dib);
  EXPECT_THAT(dib->GetScanline(0),
              testing::ElementsAre(0x33, 0x22, 0x11, 0x66, 0x55, 0x44));
}

// 16 bits per component keeps the high byte of each big-endian sample.
TEST_F(CPDFDIBTest, DefaultDecode16BitsPerComponent) {
  CPDF_TestDocument doc;
  // Two pixels, samples big-endian: R=0x1122 G=0x3344 B=0x5566, then
  // R=0x7788 G=0x99aa B=0xbbcc.
  DataVector<uint8_t> data = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66,
                              0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc};
  RetainPtr<CPDF_DIB> dib =
      LoadDeviceRgbImage(&doc, /*bits_per_component=*/16, std::move(data));
  ASSERT_TRUE(dib);
  EXPECT_THAT(dib->GetScanline(0),
              testing::ElementsAre(0x55, 0x33, 0x11, 0xbb, 0x99, 0x77));
}

TEST_F(CPDFDIBTest, JpxImageMaskWithoutBitsPerComponent) {
  CPDF_TestDocument doc;
  RetainPtr<CPDF_DIB> dib = LoadJpxImageMask(
      &doc, /*width=*/10, /*height=*/2, kJ2k1Bit10x2,
      /*bits_per_component=*/std::nullopt, /*color_space=*/nullptr,
      /*invert_decode=*/false);
  ASSERT_TRUE(dib);
  EXPECT_EQ(FXDIB_Format::k1bppMask, dib->GetFormat());
  EXPECT_THAT(dib->GetScanline(0), testing::ElementsAre(0x53, 0x7f));
  EXPECT_THAT(dib->GetScanline(1), testing::ElementsAre(0xac, 0xbf));
}

TEST_F(CPDFDIBTest, JpxImageMaskIgnoresColorSpace) {
  CPDF_TestDocument doc;
  RetainPtr<CPDF_DIB> dib =
      LoadJpxImageMask(&doc, /*width=*/10, /*height=*/2, kJ2k1Bit10x2,
                       /*bits_per_component=*/1, /*color_space=*/"DeviceRGB",
                       /*invert_decode=*/true);
  ASSERT_TRUE(dib);
  EXPECT_EQ(FXDIB_Format::k1bppMask, dib->GetFormat());
  EXPECT_FALSE(dib->GetColorSpace());
  EXPECT_THAT(dib->GetScanline(0), testing::ElementsAre(0xac, 0x80));
  EXPECT_THAT(dib->GetScanline(1), testing::ElementsAre(0x53, 0x40));
}

TEST_F(CPDFDIBTest, JpxImageMaskRejectsInvalidStreams) {
  CPDF_TestDocument doc;
  EXPECT_FALSE(LoadJpxImageMask(&doc, /*width=*/2, /*height=*/2, kJ2k8Bit2x2,
                                /*bits_per_component=*/1,
                                /*color_space=*/nullptr,
                                /*invert_decode=*/false));
  EXPECT_FALSE(LoadJpxImageMask(&doc, /*width=*/2, /*height=*/2, kJ2k1BitRgb2x2,
                                /*bits_per_component=*/1,
                                /*color_space=*/nullptr,
                                /*invert_decode=*/false));
  // Codestream dimensions smaller than dictionary /Width or /Height.
  EXPECT_FALSE(LoadJpxImageMask(&doc, /*width=*/11, /*height=*/2, kJ2k1Bit10x2,
                                /*bits_per_component=*/1,
                                /*color_space=*/nullptr,
                                /*invert_decode=*/false));
  EXPECT_FALSE(LoadJpxImageMask(&doc, /*width=*/10, /*height=*/3, kJ2k1Bit10x2,
                                /*bits_per_component=*/1,
                                /*color_space=*/nullptr,
                                /*invert_decode=*/false));
}
