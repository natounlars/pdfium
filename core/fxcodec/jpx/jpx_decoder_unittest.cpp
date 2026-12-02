// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/jpx/cjpx_decoder.h"

#include <array>
#include <vector>

#include "core/fxcrt/span.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/utils/file_util.h"
#include "testing/utils/path_service.h"

namespace fxcodec {
namespace {

void AppendU16(std::vector<uint8_t>& out, uint16_t v) {
  out.push_back(static_cast<uint8_t>(v >> 8));
  out.push_back(static_cast<uint8_t>(v));
}

void AppendU32(std::vector<uint8_t>& out, uint32_t v) {
  AppendU16(out, static_cast<uint16_t>(v >> 16));
  AppendU16(out, static_cast<uint16_t>(v));
}

void AppendBox(std::vector<uint8_t>& out,
               const char kind[4],
               pdfium::span<const uint8_t> body) {
  AppendU32(out, static_cast<uint32_t>(body.size() + 8));
  out.insert(out.end(), kind, kind + 4);
  out.insert(out.end(), body.begin(), body.end());
}

void AppendMarker(std::vector<uint8_t>& out,
                  uint16_t kind,
                  pdfium::span<const uint8_t> body) {
  AppendU16(out, kind);
  AppendU16(out, static_cast<uint16_t>(body.size() + 2));
  out.insert(out.end(), body.begin(), body.end());
}

// Builds a minimal 0-decomposition reversible J2K codestream whose empty packets
// reconstruct to mid-level 128 in every component.
std::vector<uint8_t> MakeUniformCodestream(
    uint32_t width,
    uint32_t height,
    pdfium::span<const std::pair<uint8_t, uint8_t>> subsampling) {
  std::vector<uint8_t> stream;
  std::vector<uint8_t> siz;
  AppendU16(stream, 0xff4f);
  AppendU16(siz, 0);
  AppendU32(siz, width);
  AppendU32(siz, height);
  AppendU32(siz, 0);
  AppendU32(siz, 0);
  AppendU32(siz, width);
  AppendU32(siz, height);
  AppendU32(siz, 0);
  AppendU32(siz, 0);
  AppendU16(siz, static_cast<uint16_t>(subsampling.size()));
  for (const auto& [dx, dy] : subsampling) {
    siz.push_back(7);
    siz.push_back(dx);
    siz.push_back(dy);
  }
  AppendMarker(stream, 0xff51, siz);
  static constexpr uint8_t kCod[] = {0, 0, 0, 1, 0, 0, 0, 0, 0, 1};
  AppendMarker(stream, 0xff52, kCod);
  static constexpr uint8_t kQcd[] = {0, 0x40};
  AppendMarker(stream, 0xff5c, kQcd);
  std::vector<uint8_t> sot;
  AppendU16(sot, 0);
  AppendU32(sot, static_cast<uint32_t>(14 + subsampling.size()));
  sot.push_back(0);
  sot.push_back(1);
  AppendMarker(stream, 0xff90, sot);
  AppendU16(stream, 0xff93);
  stream.insert(stream.end(), subsampling.size(), 0);
  AppendU16(stream, 0xffd9);
  return stream;
}

TEST(JpxDecoderTest, DecodesRgbIntoPitchedBgrRows) {
  const auto src =
      GetFileContents(PathService::GetTestFilePath("RGB.jp2").c_str());
  auto decoder = CJPX_Decoder::Create(
      src, CJPX_Decoder::ColorSpaceOption::kNone, 0, /*strict_mode=*/true);
  ASSERT_TRUE(decoder);
  ASSERT_TRUE(decoder->StartDecode());
  auto info = decoder->GetInfo();
  ASSERT_EQ(info.width, 4u);
  ASSERT_EQ(info.height, 4u);
  ASSERT_EQ(info.channels, 3u);
  EXPECT_EQ(info.colorspace, CJPX_Decoder::ColorSpace::kRgb);

  constexpr size_t kPitch = 16;
  std::array<uint8_t, kPitch * 4> rgb = {};
  std::array<uint8_t, kPitch * 4> bgr = {};
  EXPECT_FALSE(decoder->Decode(rgb, 8, /*swap_rgb=*/false, 3));
  ASSERT_TRUE(decoder->Decode(rgb, kPitch, /*swap_rgb=*/false, 3));
  ASSERT_TRUE(decoder->Decode(bgr, kPitch, /*swap_rgb=*/true, 3));
  EXPECT_NE(rgb, bgr);
  for (size_t y = 0; y < 4; ++y) {
    for (size_t x = 0; x < 12; x += 3) {
      const size_t p = y * kPitch + x;
      EXPECT_EQ(rgb[p], bgr[p + 2]);
      EXPECT_EQ(rgb[p + 1], bgr[p + 1]);
      EXPECT_EQ(rgb[p + 2], bgr[p]);
    }
    for (size_t x = 12; x < kPitch; ++x) {
      EXPECT_EQ(bgr[y * kPitch + x], 0xff);
    }
  }

  constexpr size_t kExactPitch = 12;
  std::array<uint8_t, kExactPitch * 4 + 1> packed;
  packed.fill(0x5a);
  ASSERT_TRUE(decoder->Decode(packed, kExactPitch, /*swap_rgb=*/false, 3));
  for (size_t y = 0; y < 4; ++y) {
    for (size_t x = 0; x < kExactPitch; ++x) {
      EXPECT_EQ(packed[y * kExactPitch + x], rgb[y * kPitch + x]);
    }
  }
  EXPECT_EQ(packed.back(), 0x5a);
}

TEST(JpxDecoderTest, RejectsEmptyAndShortInput) {
  const auto src =
      GetFileContents(PathService::GetTestFilePath("RGB.jp2").c_str());
  ASSERT_GT(src.size(), 12u);
  for (size_t size = 0; size < 12; ++size) {
    EXPECT_FALSE(CJPX_Decoder::Create(pdfium::span(src).first(size),
                                      CJPX_Decoder::ColorSpaceOption::kNone, 0,
                                      /*strict_mode=*/true));
  }
}

TEST(JpxDecoderTest, RejectsTruncatedImageData) {
  const auto src =
      GetFileContents(PathService::GetTestFilePath("RGB.jp2").c_str());
  ASSERT_GT(src.size(), 16u);
  auto decoder = CJPX_Decoder::Create(pdfium::span(src).first(src.size() - 16),
                                      CJPX_Decoder::ColorSpaceOption::kNone, 0,
                                      /*strict_mode=*/true);
  EXPECT_FALSE(decoder && decoder->StartDecode());
}

class JpxSyccDecoderTest : public testing::TestWithParam<const char*> {};

TEST_P(JpxSyccDecoderTest, ConvertsToFullSizeRgb) {
  SCOPED_TRACE(GetParam());
  const auto src =
      GetFileContents(PathService::GetTestFilePath(GetParam()).c_str());
  auto decoder = CJPX_Decoder::Create(
      src, CJPX_Decoder::ColorSpaceOption::kNone, 0, /*strict_mode=*/true);
  ASSERT_TRUE(decoder);
  ASSERT_TRUE(decoder->StartDecode());
  const auto info = decoder->GetInfo();
  ASSERT_EQ(info.width, 5u);
  ASSERT_EQ(info.height, 3u);
  ASSERT_EQ(info.channels, 3u);
  EXPECT_EQ(info.colorspace, CJPX_Decoder::ColorSpace::kRgb);

  constexpr size_t kPitch = 16;
  std::array<uint8_t, kPitch * 3> rgb = {};
  ASSERT_TRUE(decoder->Decode(rgb, kPitch, /*swap_rgb=*/false, 3));
  // Lossless fixtures use Y = 25 + 40*y + 25*x and alternate chroma
  // samples (128, 128) and (144, 112) across each chroma row.
  for (size_t y = 0; y < 3; ++y) {
    for (size_t x : {0u, 4u}) {
      const int luma = 25 + y * 40 + x * 25;
      for (size_t c = 0; c < 3; ++c) {
        EXPECT_NEAR(rgb[y * kPitch + 3 * x + c], luma, 1);
      }
    }
    // Column 3 maps to a non-neutral sample in all three layouts.
    const size_t p = y * kPitch + 3 * 3;
    EXPECT_LT(rgb[p], rgb[p + 1]);
    EXPECT_LT(rgb[p + 1], rgb[p + 2]);
  }
}

INSTANTIATE_TEST_SUITE_P(SamplingLayouts,
                         JpxSyccDecoderTest,
                         testing::Values("jpx_sycc420.jp2",
                                         "jpx_sycc422.jp2",
                                         "jpx_sycc444.jp2"));

TEST(JpxDecoderTest, DecodesSubsampledUniformCodestream) {
  static constexpr std::array<std::pair<uint8_t, uint8_t>, 3> kSub2x2 = {
      {{2, 2}, {2, 2}, {2, 2}}};
  const auto src = MakeUniformCodestream(4, 4, kSub2x2);
  auto decoder = CJPX_Decoder::Create(
      src, CJPX_Decoder::ColorSpaceOption::kNone, 0, /*strict_mode=*/true);
  ASSERT_TRUE(decoder);
  EXPECT_EQ(decoder->GetInfo().width, 2u);
  EXPECT_EQ(decoder->GetInfo().height, 2u);
  ASSERT_TRUE(decoder->StartDecode());
  const auto info = decoder->GetInfo();
  ASSERT_EQ(info.width, 2u);
  ASSERT_EQ(info.height, 2u);
  ASSERT_EQ(info.channels, 3u);
  EXPECT_EQ(info.colorspace, CJPX_Decoder::ColorSpace::kSycc);

  std::array<uint8_t, 8 * 2> out = {};
  ASSERT_TRUE(decoder->Decode(out, 8, /*swap_rgb=*/false, 3));
  for (size_t y = 0; y < 2; ++y) {
    for (size_t x = 0; x < 6; ++x) {
      EXPECT_EQ(out[y * 8 + x], 128u);
    }
  }
}

TEST(JpxDecoderTest, DecodesRawSubsampledYcbcrCodestream) {
  static constexpr std::array<std::pair<uint8_t, uint8_t>, 3> kYuv420 = {
      {{1, 1}, {2, 2}, {2, 2}}};
  const auto src = MakeUniformCodestream(4, 4, kYuv420);
  auto decoder = CJPX_Decoder::Create(
      src, CJPX_Decoder::ColorSpaceOption::kNone, 0, /*strict_mode=*/true);
  ASSERT_TRUE(decoder);
  ASSERT_TRUE(decoder->StartDecode());
  const auto info = decoder->GetInfo();
  ASSERT_EQ(info.width, 4u);
  ASSERT_EQ(info.height, 4u);
  ASSERT_EQ(info.channels, 3u);
  EXPECT_EQ(info.colorspace, CJPX_Decoder::ColorSpace::kRgb);

  std::array<uint8_t, 16 * 4> out = {};
  ASSERT_TRUE(decoder->Decode(out, 16, /*swap_rgb=*/false, 3));
  for (size_t y = 0; y < 4; ++y) {
    for (size_t x = 0; x < 12; ++x) {
      EXPECT_NEAR(out[y * 16 + x], 128, 1);
    }
  }
}

TEST(JpxDecoderTest, DecodesSycc420WithIndexedColorSpaceOption) {
  const auto src =
      GetFileContents(PathService::GetTestFilePath("jpx_sycc420.jp2").c_str());
  auto decoder = CJPX_Decoder::Create(
      src, CJPX_Decoder::ColorSpaceOption::kIndexed, 0, /*strict_mode=*/false);
  ASSERT_TRUE(decoder);
  ASSERT_TRUE(decoder->StartDecode());
  const auto info = decoder->GetInfo();
  ASSERT_EQ(info.width, 5u);
  ASSERT_EQ(info.height, 3u);
  ASSERT_EQ(info.channels, 3u);
  EXPECT_EQ(info.colorspace, CJPX_Decoder::ColorSpace::kRgb);

  std::array<uint8_t, 16 * 3> out = {};
  ASSERT_TRUE(decoder->Decode(out, 16, /*swap_rgb=*/false, 3));
}

TEST(JpxDecoderTest, DecodesLenientTrailingNewlineWithIndexedOption) {
  auto src = GetFileContents(PathService::GetTestFilePath("RGB.jp2").c_str());
  ASSERT_FALSE(src.empty());
  src.push_back('\n');
  auto decoder = CJPX_Decoder::Create(
      src, CJPX_Decoder::ColorSpaceOption::kIndexed, 0, /*strict_mode=*/false);
  ASSERT_TRUE(decoder);
  ASSERT_TRUE(decoder->StartDecode());
  const auto info = decoder->GetInfo();
  ASSERT_EQ(info.width, 4u);
  ASSERT_EQ(info.height, 4u);
  ASSERT_EQ(info.channels, 3u);

  std::array<uint8_t, 16 * 4> out = {};
  ASSERT_TRUE(decoder->Decode(out, 16, /*swap_rgb=*/false, 3));
}

TEST(JpxDecoderTest, DecodesStrictJpxBaselineContainer) {
  static constexpr std::array<std::pair<uint8_t, uint8_t>, 1> kGray = {
      {{1, 1}}};
  const auto cs = MakeUniformCodestream(1, 1, kGray);
  std::vector<uint8_t> jpx;
  static constexpr uint8_t kSig[] = {0x0d, 0x0a, 0x87, 0x0a};
  AppendBox(jpx, "jP  ", kSig);
  static constexpr uint8_t kFtyp[] = {'j', 'p', 'x', 'b', 0,   0,
                                      0,   0,   'j', 'p', 'x', 'b'};
  AppendBox(jpx, "ftyp", kFtyp);
  std::vector<uint8_t> ihdr;
  AppendU32(ihdr, 1);
  AppendU32(ihdr, 1);
  AppendU16(ihdr, 1);
  ihdr.insert(ihdr.end(), {7, 7, 0, 0});
  static constexpr uint8_t kColr[] = {1, 0, 0, 0, 0, 0, 17};
  std::vector<uint8_t> jp2h;
  AppendBox(jp2h, "ihdr", ihdr);
  AppendBox(jp2h, "colr", kColr);
  AppendBox(jpx, "jp2h", jp2h);
  AppendBox(jpx, "jp2c", cs);

  auto decoder = CJPX_Decoder::Create(
      jpx, CJPX_Decoder::ColorSpaceOption::kNone, 0, /*strict_mode=*/true);
  ASSERT_TRUE(decoder);
  ASSERT_TRUE(decoder->StartDecode());
  const auto info = decoder->GetInfo();
  ASSERT_EQ(info.width, 1u);
  ASSERT_EQ(info.height, 1u);
  ASSERT_EQ(info.channels, 1u);
  EXPECT_EQ(info.colorspace, CJPX_Decoder::ColorSpace::kGray);

  std::array<uint8_t, 4> out = {};
  ASSERT_TRUE(decoder->Decode(out, 4, /*swap_rgb=*/false, 1));
  EXPECT_EQ(out[0], 128u);
}

TEST(JpxDecoderTest, ReordersCdefChannelsIntoRgbOrder) {
  static constexpr std::array<std::pair<uint8_t, uint8_t>, 1> kGray = {
      {{1, 1}}};
  const auto cs = MakeUniformCodestream(1, 1, kGray);
  std::vector<uint8_t> jp2;
  static constexpr uint8_t kSig[] = {0x0d, 0x0a, 0x87, 0x0a};
  AppendBox(jp2, "jP  ", kSig);
  static constexpr uint8_t kFtyp[] = {'j', 'p', '2', ' ', 0,   0,
                                      0,   0,   'j', 'p', '2', ' '};
  AppendBox(jp2, "ftyp", kFtyp);
  std::vector<uint8_t> ihdr;
  AppendU32(ihdr, 1);
  AppendU32(ihdr, 1);
  AppendU16(ihdr, 1);
  ihdr.insert(ihdr.end(), {7, 7, 0, 0});
  static constexpr uint8_t kColr[] = {1, 0, 0, 0, 0, 0, 16};
  // 256-entry 3-column palette where index 128 maps to (10, 20, 30).
  std::vector<uint8_t> pclr;
  AppendU16(pclr, 256);
  pclr.insert(pclr.end(), {3, 7, 7, 7});
  for (uint32_t i = 0; i < 256; ++i) {
    if (i == 128) {
      pclr.insert(pclr.end(), {10, 20, 30});
    } else {
      pclr.insert(pclr.end(), {0, 0, 0});
    }
  }
  static constexpr uint8_t kCmap[] = {0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 1, 2};
  // Declare mapped channels in reversed order: ch0=B(3), ch1=G(2), ch2=R(1).
  static constexpr uint8_t kCdef[] = {
      0, 3, 0, 0, 0, 0, 0, 3, 0, 1, 0, 0, 0, 2, 0, 2, 0, 0, 0, 1};
  std::vector<uint8_t> jp2h;
  AppendBox(jp2h, "ihdr", ihdr);
  AppendBox(jp2h, "colr", kColr);
  AppendBox(jp2h, "pclr", pclr);
  AppendBox(jp2h, "cmap", kCmap);
  AppendBox(jp2h, "cdef", kCdef);
  AppendBox(jp2, "jp2h", jp2h);
  AppendBox(jp2, "jp2c", cs);

  auto decoder = CJPX_Decoder::Create(
      jp2, CJPX_Decoder::ColorSpaceOption::kNone, 0, /*strict_mode=*/true);
  ASSERT_TRUE(decoder);
  ASSERT_TRUE(decoder->StartDecode());
  const auto info = decoder->GetInfo();
  ASSERT_EQ(info.width, 1u);
  ASSERT_EQ(info.height, 1u);
  ASSERT_EQ(info.channels, 3u);
  EXPECT_EQ(info.colorspace, CJPX_Decoder::ColorSpace::kRgb);

  std::array<uint8_t, 4> out = {};
  ASSERT_TRUE(decoder->Decode(out, 4, /*swap_rgb=*/false, 3));
  EXPECT_EQ(out[0], 30u);
  EXPECT_EQ(out[1], 20u);
  EXPECT_EQ(out[2], 10u);
}

TEST(JpxDecoderTest, PreservesImplicitColorBeforeWholeImageAlpha) {
  static constexpr std::array<std::pair<uint8_t, uint8_t>, 1> kGray = {
      {{1, 1}}};
  const auto cs = MakeUniformCodestream(1, 1, kGray);
  std::vector<uint8_t> jp2;
  static constexpr uint8_t kSig[] = {0x0d, 0x0a, 0x87, 0x0a};
  AppendBox(jp2, "jP  ", kSig);
  static constexpr uint8_t kFtyp[] = {'j', 'p', '2', ' ', 0,   0,
                                      0,   0,   'j', 'p', '2', ' '};
  AppendBox(jp2, "ftyp", kFtyp);
  std::vector<uint8_t> ihdr;
  AppendU32(ihdr, 1);
  AppendU32(ihdr, 1);
  AppendU16(ihdr, 1);
  ihdr.insert(ihdr.end(), {7, 7, 0, 0});
  static constexpr uint8_t kColr[] = {1, 0, 0, 0, 0, 0, 17};
  // 256-entry 2-column palette where index 128 maps to (gray=42, alpha=200).
  std::vector<uint8_t> pclr;
  AppendU16(pclr, 256);
  pclr.insert(pclr.end(), {2, 7, 7});
  for (uint32_t i = 0; i < 256; ++i) {
    if (i == 128) {
      pclr.insert(pclr.end(), {42, 200});
    } else {
      pclr.insert(pclr.end(), {0, 0});
    }
  }
  static constexpr uint8_t kCmap[] = {0, 0, 1, 0, 0, 0, 1, 1};
  // cdef declares channel 0 as whole-image color and channel 1 as whole-image
  // opacity (matching jp2_alpha_whole_image.jp2).
  static constexpr uint8_t kCdef[] = {0, 2, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0};
  std::vector<uint8_t> jp2h;
  AppendBox(jp2h, "ihdr", ihdr);
  AppendBox(jp2h, "colr", kColr);
  AppendBox(jp2h, "pclr", pclr);
  AppendBox(jp2h, "cmap", kCmap);
  AppendBox(jp2h, "cdef", kCdef);
  AppendBox(jp2, "jp2h", jp2h);
  AppendBox(jp2, "jp2c", cs);

  auto decoder = CJPX_Decoder::Create(
      jp2, CJPX_Decoder::ColorSpaceOption::kNone, 0, /*strict_mode=*/true);
  ASSERT_TRUE(decoder);
  ASSERT_TRUE(decoder->StartDecode());
  const auto info = decoder->GetInfo();
  ASSERT_EQ(info.width, 1u);
  ASSERT_EQ(info.height, 1u);
  ASSERT_EQ(info.channels, 2u);
  EXPECT_EQ(info.colorspace, CJPX_Decoder::ColorSpace::kGray);

  std::array<uint8_t, 4> out = {};
  ASSERT_TRUE(decoder->Decode(out, 4, /*swap_rgb=*/false, 2));
  EXPECT_EQ(out[0], 42u);
  EXPECT_EQ(out[1], 200u);
}

}  // namespace
}  // namespace fxcodec
