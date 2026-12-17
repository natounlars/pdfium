// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/agg/cfx_agg_devicedriver.h"

#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <array>
#include <vector>

#include "core/fxcrt/check.h"
#include "core/fxcrt/fx_coordinates.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxcrt/span_util.h"
#include "core/fxcrt/zip.h"
#include "core/fxge/agg/cfx_agg_devicedriver_hwy.h"
#include "core/fxge/cfx_fillrenderoptions.h"
#include "core/fxge/cfx_path.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/dib/fx_dib.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace pdfium {

namespace {

// Rect clip at x = 3 leaves 67-pixel spans (64 + 3): several vector iterations
// and a 3-pixel tail on every target.
constexpr int kApiWidth = 70;
constexpr int kApiHeight = 16;

FX_BGRA_STRUCT<uint8_t> MakeSpanDestPixel(size_t i, uint8_t alpha) {
  return {.blue = static_cast<uint8_t>(i * 7),
          .green = static_cast<uint8_t>(i * 13 + 5),
          .red = static_cast<uint8_t>(i * 29 + 11),
          .alpha = alpha};
}

RetainPtr<CFX_DIBitmap> CreatePatternBitmap() {
  auto bitmap = MakeRetain<CFX_DIBitmap>();
  CHECK(bitmap->Create(kApiWidth, kApiHeight, FXDIB_Format::kBgra));
  for (int row = 0; row < kApiHeight; ++row) {
    auto scan = bitmap->GetWritableScanlineAs<FX_BGRA_STRUCT<uint8_t>>(row);
    for (int col = 0; col < kApiWidth; ++col) {
      // Alpha hits both 0 and 255.
      const size_t i = static_cast<size_t>(row * kApiWidth + col);
      scan[static_cast<size_t>(col)] =
          MakeSpanDestPixel(i, static_cast<uint8_t>(i * 37 + 11));
    }
  }
  return bitmap;
}

// Axis-aligned, so `SetClip_PathFill()` takes the rect path: no clip mask.
CFX_Path CreateRectPath() {
  CFX_Path path;
  path.AppendFloatRect(CFX_FloatRect(3, 0, kApiWidth, kApiHeight));
  return path;
}

// Not a rect, and far outside the bitmap: the clip mask is 255 everywhere.
CFX_Path CreateDiamondPath() {
  CFX_Path path;
  path.AppendPoint(CFX_PointF(-500, 8), CFX_Path::Point::Type::kMove);
  path.AppendPoint(CFX_PointF(33, -500), CFX_Path::Point::Type::kLine);
  path.AppendPoint(CFX_PointF(600, 8), CFX_Path::Point::Type::kLine);
  path.AppendPointAndClose(CFX_PointF(33, 500), CFX_Path::Point::Type::kLine);
  return path;
}

// Fractional vertices; crosses x = 3 and the right edge, slanted edges.
CFX_Path CreatePolygonPath() {
  CFX_Path path;
  path.AppendPoint(CFX_PointF(-4.3f, 2.6f), CFX_Path::Point::Type::kMove);
  path.AppendPoint(CFX_PointF(40.7f, -1.4f), CFX_Path::Point::Type::kLine);
  path.AppendPoint(CFX_PointF(80.2f, 7.9f), CFX_Path::Point::Type::kLine);
  path.AppendPoint(CFX_PointF(62.6f, 18.7f), CFX_Path::Point::Type::kLine);
  path.AppendPointAndClose(CFX_PointF(-2.4f, 12.3f),
                           CFX_Path::Point::Type::kLine);
  return path;
}

enum class SpanCover { kFull, kZero, kOpaque, kVaried };
enum class SpanDest { kOpaque, kTransparent, kVaried };

// Scalar `CFX_AggRenderer::CompositeSpanARGB()` math, normal byte order.
// Empty `cover`: full cover.
void RefSpanARGB(FX_BGRA_STRUCT<uint8_t> color,
                 pdfium::span<const uint8_t> cover,
                 pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest) {
  for (size_t i = 0; i < dest.size(); ++i) {
    const int src_alpha =
        cover.empty() ? color.alpha : color.alpha * cover[i] / 255;
    if (src_alpha == 0) {
      continue;
    }
    if (src_alpha == 255) {
      dest[i] = color;
      continue;
    }
    if (dest[i].alpha == 0) {
      dest[i] = {.blue = color.blue,
                 .green = color.green,
                 .red = color.red,
                 .alpha = static_cast<uint8_t>(src_alpha)};
      continue;
    }
    const uint8_t dest_alpha = static_cast<uint8_t>(
        dest[i].alpha + src_alpha - dest[i].alpha * src_alpha / 255);
    const int alpha_ratio = src_alpha * 255 / dest_alpha;
    dest[i].blue =
        static_cast<uint8_t>(AlphaMerge(dest[i].blue, color.blue, alpha_ratio));
    dest[i].green = static_cast<uint8_t>(
        AlphaMerge(dest[i].green, color.green, alpha_ratio));
    dest[i].red =
        static_cast<uint8_t>(AlphaMerge(dest[i].red, color.red, alpha_ratio));
    dest[i].alpha = dest_alpha;
  }
}

std::vector<uint8_t> MakeSpanCover(size_t width, SpanCover pattern) {
  std::vector<uint8_t> cover;
  if (pattern == SpanCover::kFull) {
    return cover;
  }
  cover.resize(width);
  for (size_t i = 0; i < width; ++i) {
    switch (pattern) {
      case SpanCover::kFull:
      case SpanCover::kZero:
        cover[i] = 0;
        break;
      case SpanCover::kOpaque:
        cover[i] = 255;
        break;
      case SpanCover::kVaried:
        cover[i] = static_cast<uint8_t>(i * 53 + 9);
        break;
    }
  }
  return cover;
}

std::vector<FX_BGRA_STRUCT<uint8_t>> MakeSpanDest(size_t width,
                                                  SpanDest pattern) {
  std::vector<FX_BGRA_STRUCT<uint8_t>> dest(width);
  for (size_t i = 0; i < width; ++i) {
    uint8_t alpha = 0;
    switch (pattern) {
      case SpanDest::kOpaque:
        alpha = 255;
        break;
      case SpanDest::kTransparent:
        alpha = 0;
        break;
      case SpanDest::kVaried:
        alpha = static_cast<uint8_t>(i * 37 + 11);
        break;
    }
    dest[i] = MakeSpanDestPixel(i, alpha);
  }
  return dest;
}

struct SpanStorage {
  std::vector<uint8_t> cover;
  std::vector<uint8_t> actual;
  std::vector<uint8_t> expected;
};

// Byte offsets exercise unaligned loads and stores; sentinel bytes around the
// span check that nothing outside it is written.
void CheckSpanARGB(FX_BGRA_STRUCT<uint8_t> color,
                   pdfium::span<const uint8_t> cover,
                   pdfium::span<const FX_BGRA_STRUCT<uint8_t>> input,
                   size_t offset,
                   SpanStorage& storage) {
  static_assert(alignof(FX_BGRA_STRUCT<uint8_t>) == 1);
  const size_t width = input.size();
  storage.cover.assign(cover.size() + offset + 1, 0xA5);
  pdfium::span<const uint8_t> cover_span;
  if (!cover.empty()) {
    auto cover_dest = pdfium::span(storage.cover).subspan(offset, cover.size());
    for (auto [in, out] : fxcrt::Zip(cover, cover_dest)) {
      out = in;
    }
    cover_span = cover_dest;
  }
  storage.actual.assign(width * 4 + offset + 4, 0xA5);
  auto actual = fxcrt::reinterpret_span<FX_BGRA_STRUCT<uint8_t>>(
      pdfium::span(storage.actual).subspan(offset, width * 4));
  for (auto [in, out] : fxcrt::Zip(input, actual)) {
    out = in;
  }
  storage.expected = storage.actual;
  RefSpanARGB(color, cover_span,
              fxcrt::reinterpret_span<FX_BGRA_STRUCT<uint8_t>>(
                  pdfium::span(storage.expected).subspan(offset, width * 4)));
  CompositeSpanARGBSimd(color, cover_span, actual);
  EXPECT_EQ(storage.actual, storage.expected);
}

}  // namespace

// The clip mask path is the oracle: an all-255 mask gives the same source
// alpha as no clip, so both bitmaps must match byte for byte.
TEST(CFXAggDeviceDriverTest, CompositeSpanARGBMatchesClipMaskPath) {
  const CFX_Path rect_path = CreateRectPath();
  const CFX_Path diamond_path = CreateDiamondPath();
  const CFX_Path polygon_path = CreatePolygonPath();
  const CFX_FillRenderOptions clip_options =
      CFX_FillRenderOptions::WindingOptions();
  for (bool rgb_byte_order : {false, true}) {
    for (uint32_t alpha : {0x01u, 0x80u, 0xFFu}) {
      for (bool full_cover : {false, true}) {
        SCOPED_TRACE(testing::Message()
                     << "rgb_byte_order=" << rgb_byte_order
                     << " alpha=" << alpha << " full_cover=" << full_cover);
        RetainPtr<CFX_DIBitmap> actual = CreatePatternBitmap();
        RetainPtr<CFX_DIBitmap> expected = CreatePatternBitmap();
        const pdfium::span<const uint8_t> initial = actual->GetBuffer();
        const std::vector<uint8_t> original(initial.begin(), initial.end());
        CFX_AggDeviceDriver actual_driver(actual, rgb_byte_order, nullptr);
        CFX_AggDeviceDriver expected_driver(expected, rgb_byte_order, nullptr);
        ASSERT_TRUE(
            actual_driver.SetClip_PathFill(rect_path, nullptr, clip_options));
        ASSERT_TRUE(
            expected_driver.SetClip_PathFill(rect_path, nullptr, clip_options));
        ASSERT_TRUE(expected_driver.SetClip_PathFill(diamond_path, nullptr,
                                                     clip_options));
        EXPECT_EQ(FX_RECT(3, 0, kApiWidth, kApiHeight),
                  actual_driver.GetClipBox());
        EXPECT_EQ(FX_RECT(3, 0, kApiWidth, kApiHeight),
                  expected_driver.GetClipBox());

        CFX_FillRenderOptions fill_options =
            CFX_FillRenderOptions::WindingOptions();
        fill_options.full_cover = full_cover;
        const uint32_t color = (alpha << 24) | 0x00204080;
        ASSERT_TRUE(actual_driver.DrawPath(polygon_path, nullptr, nullptr,
                                           color, 0, /*group_knockout=*/false,
                                           fill_options));
        ASSERT_TRUE(
            expected_driver.DrawPath(polygon_path, nullptr, nullptr, color, 0,
                                     /*group_knockout=*/false, fill_options));

        EXPECT_TRUE(
            std::ranges::equal(actual->GetBuffer(), expected->GetBuffer()));
        EXPECT_FALSE(std::ranges::equal(actual->GetBuffer(), original));
      }
    }
  }
}

// Full cover with a clip mask (SIMD) vs partial cover with a clip mask
// (scalar): cover is 255 everywhere, so both source alphas are
// alpha * clip / 255. Rect clip first: every span is 67 pixels.
TEST(CFXAggDeviceDriverTest, CompositeSpanARGBFullCoverClipMatchesCoverClip) {
  const CFX_Path rect_path = CreateRectPath();
  const CFX_Path clip_path = CreatePolygonPath();
  const CFX_Path fill_path = CreateDiamondPath();
  const CFX_FillRenderOptions clip_options =
      CFX_FillRenderOptions::WindingOptions();
  for (bool rgb_byte_order : {false, true}) {
    for (uint32_t alpha : {0x01u, 0x80u, 0xFFu}) {
      SCOPED_TRACE(testing::Message() << "rgb_byte_order=" << rgb_byte_order
                                      << " alpha=" << alpha);
      RetainPtr<CFX_DIBitmap> actual = CreatePatternBitmap();
      RetainPtr<CFX_DIBitmap> expected = CreatePatternBitmap();
      const pdfium::span<const uint8_t> initial = actual->GetBuffer();
      const std::vector<uint8_t> original(initial.begin(), initial.end());
      CFX_AggDeviceDriver actual_driver(actual, rgb_byte_order, nullptr);
      CFX_AggDeviceDriver expected_driver(expected, rgb_byte_order, nullptr);
      ASSERT_TRUE(
          actual_driver.SetClip_PathFill(rect_path, nullptr, clip_options));
      ASSERT_TRUE(
          expected_driver.SetClip_PathFill(rect_path, nullptr, clip_options));
      ASSERT_TRUE(
          actual_driver.SetClip_PathFill(clip_path, nullptr, clip_options));
      ASSERT_TRUE(
          expected_driver.SetClip_PathFill(clip_path, nullptr, clip_options));
      EXPECT_EQ(FX_RECT(3, 0, kApiWidth, kApiHeight),
                actual_driver.GetClipBox());
      EXPECT_EQ(FX_RECT(3, 0, kApiWidth, kApiHeight),
                expected_driver.GetClipBox());

      CFX_FillRenderOptions fill_options =
          CFX_FillRenderOptions::WindingOptions();
      const uint32_t color = (alpha << 24) | 0x00204080;
      fill_options.full_cover = true;
      ASSERT_TRUE(actual_driver.DrawPath(fill_path, nullptr, nullptr, color, 0,
                                         /*group_knockout=*/false,
                                         fill_options));
      fill_options.full_cover = false;
      ASSERT_TRUE(expected_driver.DrawPath(fill_path, nullptr, nullptr, color,
                                           0, /*group_knockout=*/false,
                                           fill_options));

      EXPECT_TRUE(
          std::ranges::equal(actual->GetBuffer(), expected->GetBuffer()));
      EXPECT_FALSE(std::ranges::equal(actual->GetBuffer(), original));
    }
  }
}

// Every alpha; widths across lane counts, cover and dest regimes, unaligned
// offsets.
TEST(CFXAggDeviceDriverTest, CompositeSpanARGBSimdMatchesScalar) {
  constexpr auto kWidths =
      std::to_array<size_t>({0,  1,  2,  3,  4,  5,  6,  7,  8,   9,  15,
                             16, 17, 31, 32, 33, 63, 64, 65, 100, 257});
  constexpr auto kCovers =
      std::to_array<SpanCover>({SpanCover::kFull, SpanCover::kZero,
                                SpanCover::kOpaque, SpanCover::kVaried});
  constexpr auto kDests = std::to_array<SpanDest>(
      {SpanDest::kOpaque, SpanDest::kTransparent, SpanDest::kVaried});
  SpanStorage storage;
  for (size_t width : kWidths) {
    for (SpanCover cover_pattern : kCovers) {
      const std::vector<uint8_t> cover = MakeSpanCover(width, cover_pattern);
      for (SpanDest dest_pattern : kDests) {
        const std::vector<FX_BGRA_STRUCT<uint8_t>> input =
            MakeSpanDest(width, dest_pattern);
        for (int alpha = 0; alpha <= 255; ++alpha) {
          const FX_BGRA_STRUCT<uint8_t> color = {
              .blue = 10,
              .green = 200,
              .red = 90,
              .alpha = static_cast<uint8_t>(alpha)};
          for (size_t offset : {0u, 1u, 2u, 3u}) {
            SCOPED_TRACE(testing::Message()
                         << "width=" << width << " alpha=" << alpha
                         << " cover=" << static_cast<int>(cover_pattern)
                         << " dest=" << static_cast<int>(dest_pattern)
                         << " offset=" << offset);
            CheckSpanARGB(color, cover, input, offset, storage);
          }
        }
      }
    }
  }
}

// Opaque color, so the source alpha is the cover. Every source/destination
// alpha pair, variable cover path.
TEST(CFXAggDeviceDriverTest, CompositeSpanARGBSimdAllSourceAndDestAlpha) {
  constexpr size_t kWidth = 256 * 256;
  const FX_BGRA_STRUCT<uint8_t> color = {
      .blue = 10, .green = 200, .red = 90, .alpha = 255};
  std::vector<uint8_t> cover(kWidth);
  std::vector<FX_BGRA_STRUCT<uint8_t>> input(kWidth);
  for (size_t i = 0; i < kWidth; ++i) {
    cover[i] = static_cast<uint8_t>(i >> 8);
    input[i] = MakeSpanDestPixel(i, static_cast<uint8_t>(i & 0xFF));
  }
  SpanStorage storage;
  CheckSpanARGB(color, cover, input, /*offset=*/0, storage);
}

}  // namespace pdfium
