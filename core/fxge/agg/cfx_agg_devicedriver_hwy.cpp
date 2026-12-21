// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/agg/cfx_agg_devicedriver_hwy.h"

#include <stddef.h>
#include <stdint.h>

#include "core/fxcrt/check.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/numerics/safe_conversions.h"
#include "core/fxcrt/span.h"
#include "core/fxcrt/zip.h"
#include "core/fxge/dib/fx_dib.h"

#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "core/fxge/agg/cfx_agg_devicedriver_hwy.cpp"
#include "third_party/highway/src/hwy/foreach_target.h"  // IWYU pragma: keep

#include "third_party/highway/src/hwy/highway.h"

HWY_BEFORE_NAMESPACE();
namespace fxge_agg_simd {
namespace HWY_NAMESPACE {
namespace {

namespace hn = hwy::HWY_NAMESPACE;

#if HWY_TARGET != HWY_SCALAR
using D32 = hn::ScalableTag<uint32_t>;
using D16 = hn::Repartition<uint16_t, D32>;
using D8 = hn::Repartition<uint8_t, D32>;
using DI = hn::Repartition<int32_t, D32>;
using DF = hn::Repartition<float, D32>;

// Exact floor(x / 255) for uint16_t lanes and x in [0, 65025]: 255 * 257 =
// 65535, so (x + 1) * 257 / 65536 is within 1/255 below (x + 1) / 255.
// x + 1 <= 65026, so the addition does not overflow.
HWY_INLINE hn::Vec<D16> Div255(hn::Vec<D16> x) {
  const D16 d16;
  return hn::MulHigh(hn::Add(x, hn::Set(d16, 1)), hn::Set(d16, 257));
}

// floor(src_alpha * 255 / dest_alpha). (src_alpha * 255 + 0.5) / dest_alpha
// is >= 1/510 from an integer, so truncation is exact even with the
// approximate Armv7 f32 divide.
HWY_INLINE hn::Vec<D32> SpanRatio(hn::Vec<D32> src_alpha,
                                  hn::Vec<D32> dest_alpha) {
  const D32 d;
  const DI di;
  const DF df;
  const hn::Vec<DF> num =
      hn::MulAdd(hn::ConvertTo(df, hn::BitCast(di, src_alpha)),
                 hn::Set(df, 255.0f), hn::Set(df, 0.5f));
  // Max: lanes with src_alpha == dest_alpha == 0.
  const hn::Vec<DF> den = hn::Max(
      hn::ConvertTo(df, hn::BitCast(di, dest_alpha)), hn::Set(df, 1.0f));
  return hn::BitCast(d, hn::ConvertInRangeTo(di, hn::Div(num, den)));
}

// AlphaMerge() of B, G, R with `alpha_ratio`; alpha from `dest_alpha`.
// `color_blue_red16`: (blue, red) u16 pairs, `color_green16`: (green, 0).
HWY_INLINE hn::Vec<D32> SpanMerge(hn::Vec<D32> back,
                                  hn::Vec<D32> alpha_ratio,
                                  hn::Vec<D32> dest_alpha,
                                  hn::Vec<D16> color_blue_red16,
                                  hn::Vec<D16> color_green16) {
  const D32 d;
  const D16 d16;
  // u16 pairs per pixel: (blue, red), (green, alpha). Sums <= 65025.
  const hn::Vec<D16> ratio16 =
      hn::BitCast(d16, hn::Or(alpha_ratio, hn::ShiftLeft<16>(alpha_ratio)));
  const hn::Vec<D16> inv_ratio16 = hn::Sub(hn::Set(d16, 255), ratio16);
  const hn::Vec<D16> back16 = hn::BitCast(d16, back);
  const hn::Vec<D16> back_blue_red16 = hn::And(back16, hn::Set(d16, 0x00FF));
  const hn::Vec<D16> back_green_alpha16 = hn::ShiftRight<8>(back16);
  const hn::Vec<D16> merged_blue_red16 =
      Div255(hn::Add(hn::Mul(back_blue_red16, inv_ratio16),
                     hn::Mul(color_blue_red16, ratio16)));
  const hn::Vec<D16> merged_green_alpha16 =
      Div255(hn::Add(hn::Mul(back_green_alpha16, inv_ratio16),
                     hn::Mul(color_green16, ratio16)));
  const hn::Vec<D32> bgr = hn::BitCast(
      d, hn::Or(merged_blue_red16, hn::ShiftLeft<8>(merged_green_alpha16)));
  // Not OrAnd: AVX-512 ternlog blocks the byte-blend fold.
  return hn::Or(hn::And(bgr, hn::Set(d, 0x00FFFFFFu)),
                hn::ShiftLeft<24>(dest_alpha));
}
#endif  // HWY_TARGET != HWY_SCALAR

// src_alpha 0: keep. src_alpha 255 or pixel alpha 0: {color, src_alpha}.
// Else blend.
void SpanPixel(FX_BGRA_STRUCT<uint8_t> color,
               uint8_t src_alpha,
               FX_BGRA_STRUCT<uint8_t>& pixel) {
  if (src_alpha == 0) {
    return;
  }
  if (src_alpha == 255 || pixel.alpha == 0) {
    pixel = {color.blue, color.green, color.red, src_alpha};
    return;
  }
  const uint8_t dest_alpha = pdfium::checked_cast<uint8_t>(
      pixel.alpha + src_alpha - pixel.alpha * src_alpha / 255);
  const int alpha_ratio = src_alpha * 255 / dest_alpha;
  pixel.blue = AlphaMerge(pixel.blue, color.blue, alpha_ratio);
  pixel.green = AlphaMerge(pixel.green, color.green, alpha_ratio);
  pixel.red = AlphaMerge(pixel.red, color.red, alpha_ratio);
  pixel.alpha = dest_alpha;
}

// src_alpha 0: keep dest. src_alpha 255 or back alpha 0: {color, src_alpha}.
// Else blend.
// Byte i merges with color byte i, so rgb byte order works: caller passes red
// in `color.blue`, blue in `color.red`. 4 bytes per pixel: kBgra only.
template <bool kHasCover>
void SpanARGB(FX_BGRA_STRUCT<uint8_t> color,
              pdfium::span<const uint8_t> cover,
              pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest) {
  if constexpr (kHasCover) {
    // Make sure the compiler can see equal span sizes after the dispatch.
    cover = cover.first(dest.size());
  }
#if HWY_TARGET != HWY_SCALAR
  const D32 d;
  const D16 d16;
  const D8 d8;
  const hn::Rebind<uint8_t, D32> d8r;
  const size_t n = hn::Lanes(d);
  const hn::Vec<D32> zero = hn::Zero(d);
  const hn::Vec<D32> v255 = hn::Set(d, 255);
  const hn::Vec<D32> color_bgr =
      hn::Set(d, uint32_t{color.blue} | uint32_t{color.green} << 8 |
                     uint32_t{color.red} << 16);
  const hn::Vec<D16> color_blue_red16 = hn::BitCast(
      d16, hn::Set(d, uint32_t{color.blue} | uint32_t{color.red} << 16));
  const hn::Vec<D16> color_green16 = hn::BitCast(d16, hn::Set(d, color.green));
  const hn::Vec<D32> color_alpha = hn::Set(d, color.alpha);
  while (dest.size() >= n) {
    // src_alpha = cover ? alpha * cover / 255 : alpha.
    hn::Vec<D32> src_alpha = color_alpha;
    if constexpr (kHasCover) {
      // u16 multiply: cover in even lanes, odd lanes 0, so odd products are 0.
      const hn::Vec<D32> cover32 =
          hn::PromoteTo(d, hn::LoadU(d8r, cover.data()));
      src_alpha =
          hn::BitCast(d, Div255(hn::Mul(hn::BitCast(d16, cover32),
                                        hn::BitCast(d16, color_alpha))));
      cover = cover.subspan(n);
    }
    // back_alpha = dest_scan[3].
    const hn::Vec<D32> back =
        hn::BitCast(d, hn::LoadU(d8, pdfium::as_bytes(dest).data()));
    const hn::Vec<D32> back_alpha = hn::ShiftRight<24>(back);
    const hn::Mask<D32> src_alpha_zero = hn::Eq(src_alpha, zero);
    const hn::Mask<D32> src_alpha_0_or_255 =
        hn::Or(src_alpha_zero, hn::Eq(src_alpha, v255));
    // src_alpha 0: keep, src_alpha 255: {bgr, src_alpha} == color,
    // back_alpha 0: {bgr, src_alpha}. Else blend.
    hn::Vec<D32> result = hn::IfThenElse(
        src_alpha_zero, back, hn::Or(color_bgr, hn::ShiftLeft<24>(src_alpha)));
    // Blend is exact for all lanes, incl. no-blend ones; no select after.
    if (!hn::AllTrue(d, hn::Or(src_alpha_0_or_255, hn::Eq(back_alpha, zero)))) {
      // dest_alpha = back_alpha + src_alpha - back_alpha * src_alpha / 255.
      // u16 multiply as above.
      const hn::Vec<D32> dest_alpha =
          hn::Sub(hn::Add(back_alpha, src_alpha),
                  hn::BitCast(d, Div255(hn::Mul(hn::BitCast(d16, back_alpha),
                                                hn::BitCast(d16, src_alpha)))));
      // alpha_ratio = src_alpha * 255 / dest_alpha; src_alpha where dest_alpha
      // is 255.
      hn::Vec<D32> alpha_ratio = src_alpha;
      if (!hn::AllTrue(d, hn::Eq(dest_alpha, v255))) {
        alpha_ratio = SpanRatio(src_alpha, dest_alpha);
      }
      // AlphaMerge() of B, G, R; dest_scan[3] = dest_alpha.
      result = SpanMerge(back, alpha_ratio, dest_alpha, color_blue_red16,
                         color_green16);
    }
    hn::StoreU(hn::BitCast(d8, result), d8,
               pdfium::as_writable_bytes(dest).data());
    dest = dest.subspan(n);
  }
#endif  // HWY_TARGET != HWY_SCALAR
  if constexpr (kHasCover) {
    for (auto [pixel, cover_alpha] : fxcrt::Zip(dest, cover)) {
      SpanPixel(color,
                pdfium::checked_cast<uint8_t>(color.alpha * cover_alpha / 255),
                pixel);
    }
  } else {
    for (auto& pixel : dest) {
      SpanPixel(color, color.alpha, pixel);
    }
  }
}

void RunSpanARGB(FX_BGRA_STRUCT<uint8_t> color,
                 pdfium::span<const uint8_t> cover,
                 pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest) {
  if (cover.empty()) {
    SpanARGB<false>(color, cover, dest);
    return;
  }
  SpanARGB<true>(color, cover, dest);
}

}  // namespace
}  // namespace HWY_NAMESPACE
}  // namespace fxge_agg_simd
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
namespace fxge_agg_simd {

HWY_EXPORT(RunSpanARGB);

// Unqualified name, in-namespace: a qualified name breaks single-target
// HWY_STATIC_DISPATCH.
void DispatchSpanARGB(FX_BGRA_STRUCT<uint8_t> color,
                      pdfium::span<const uint8_t> cover,
                      pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest) {
  // SAFETY: dispatch indexes Highway's per-target table; no span macro form.
  UNSAFE_BUFFERS(HWY_DYNAMIC_DISPATCH(RunSpanARGB)(color, cover, dest));
}

}  // namespace fxge_agg_simd

void CompositeSpanARGBSimd(FX_BGRA_STRUCT<uint8_t> color,
                           pdfium::span<const uint8_t> cover_span,
                           pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest_span) {
  CHECK(cover_span.empty() || dest_span.size() <= cover_span.size());
  fxge_agg_simd::DispatchSpanARGB(color, cover_span, dest_span);
}
#endif  // HWY_ONCE
