// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stddef.h>
#include <stdint.h>

#include <array>
#include <vector>

#include "core/fxcrt/numerics/safe_conversions.h"
#include "core/fxcrt/span.h"
#include "core/fxcrt/span_util.h"
#include "core/fxcrt/to_underlying.h"
#include "core/fxcrt/zip.h"
#include "core/fxge/agg/cfx_agg_devicedriver_hwy.h"
#include "core/fxge/dib/fx_dib.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace pdfium {

namespace {

FX_BGRA_STRUCT<uint8_t> MakeSpanDestPixel(size_t i, uint8_t alpha) {
  return {.blue = pdfium::truncated_cast<uint8_t>(i * 7),
          .green = pdfium::truncated_cast<uint8_t>(i * 13 + 5),
          .red = pdfium::truncated_cast<uint8_t>(i * 29 + 11),
          .alpha = alpha};
}

enum class SpanCover { kFull, kZero, kOpaque, kVaried };
enum class SpanDest { kOpaque, kTransparent, kVaried };

// Scalar `CFX_AggRenderer::CompositeSpanARGB()` math. Empty `cover`: full
// cover. The rgb byte order loop has no transparent-dest shortcut.
void RefSpanARGB(FX_BGRA_STRUCT<uint8_t> color,
                 pdfium::span<const uint8_t> cover,
                 pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest,
                 bool rgb_byte_order) {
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
    if (!rgb_byte_order && dest[i].alpha == 0) {
      dest[i] = {.blue = color.blue,
                 .green = color.green,
                 .red = color.red,
                 .alpha = pdfium::checked_cast<uint8_t>(src_alpha)};
      continue;
    }
    const uint8_t dest_alpha = pdfium::checked_cast<uint8_t>(
        dest[i].alpha + src_alpha - dest[i].alpha * src_alpha / 255);
    const int alpha_ratio = src_alpha * 255 / dest_alpha;
    dest[i].blue = pdfium::checked_cast<uint8_t>(
        AlphaMerge(dest[i].blue, color.blue, alpha_ratio));
    dest[i].green = pdfium::checked_cast<uint8_t>(
        AlphaMerge(dest[i].green, color.green, alpha_ratio));
    dest[i].red = pdfium::checked_cast<uint8_t>(
        AlphaMerge(dest[i].red, color.red, alpha_ratio));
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
        cover[i] = pdfium::truncated_cast<uint8_t>(i * 53 + 9);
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
        alpha = pdfium::truncated_cast<uint8_t>(i * 37 + 11);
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
                   bool rgb_byte_order,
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
                  pdfium::span(storage.expected).subspan(offset, width * 4)),
              rgb_byte_order);
  CompositeSpanARGBSimd(color, cover_span, actual);
  EXPECT_EQ(storage.actual, storage.expected);
}

}  // namespace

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
              .alpha = pdfium::checked_cast<uint8_t>(alpha)};
          for (size_t offset : {0u, 1u, 2u, 3u}) {
            SCOPED_TRACE(testing::Message()
                         << "width=" << width << " alpha=" << alpha
                         << " cover=" << fxcrt::to_underlying(cover_pattern)
                         << " dest=" << fxcrt::to_underlying(dest_pattern)
                         << " offset=" << offset);
            CheckSpanARGB(color, cover, input, /*rgb_byte_order=*/false, offset,
                          storage);
          }
        }
      }
    }
  }
}

// Opaque color, so the source alpha is the cover. Every source/destination
// alpha pair, variable cover path, both byte orders.
TEST(CFXAggDeviceDriverTest, CompositeSpanARGBSimdAllSourceAndDestAlpha) {
  constexpr size_t kWidth = 256 * 256;
  const FX_BGRA_STRUCT<uint8_t> color = {
      .blue = 10, .green = 200, .red = 90, .alpha = 255};
  std::vector<uint8_t> cover(kWidth);
  std::vector<FX_BGRA_STRUCT<uint8_t>> input(kWidth);
  for (size_t i = 0; i < kWidth; ++i) {
    cover[i] = pdfium::checked_cast<uint8_t>(i >> 8);
    input[i] = MakeSpanDestPixel(i, pdfium::truncated_cast<uint8_t>(i));
  }
  SpanStorage storage;
  for (bool rgb_byte_order : {false, true}) {
    SCOPED_TRACE(testing::Message() << "rgb_byte_order=" << rgb_byte_order);
    CheckSpanARGB(color, cover, input, rgb_byte_order, /*offset=*/0, storage);
  }
}

}  // namespace pdfium
