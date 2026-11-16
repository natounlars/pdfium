// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/dib/cfx_dibitmap_hwy.h"

#include <stddef.h>
#include <stdint.h>

#include "core/fxcrt/check_op.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/span.h"
#include "core/fxcrt/zip.h"

#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "core/fxge/dib/cfx_dibitmap_hwy.cpp"
#include "third_party/highway/src/hwy/foreach_target.h"  // IWYU pragma: keep

#include "third_party/highway/src/hwy/highway.h"

HWY_BEFORE_NAMESPACE();
namespace fxge_dibitmap_simd {
namespace HWY_NAMESPACE {
namespace {

namespace hn = hwy::HWY_NAMESPACE;

// exact floor(x/255), x in [0, 65025]
template <class V>
HWY_INLINE V Div255(V x) {
  const hn::DFromV<V> d;
  return hn::ShiftRight<8>(
      hn::Add(hn::Add(x, hn::Set(d, 1)), hn::ShiftRight<8>(x)));
}

// alpha <- alpha * factor / 255, BGR untouched; factor broadcast across lanes.
// factor, alpha <= 255 -> product <= 65025, so Div255 exact (matches scalar
// alpha * bitmap_alpha / 255). Byte loads bitcast to u32 lanes.
void RunMultiplyAlpha(pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest,
                      uint32_t factor) {
#if HWY_TARGET != HWY_SCALAR
  const hn::ScalableTag<uint32_t> d;
  const hn::ScalableTag<uint8_t> d8;
  const size_t n = hn::Lanes(d);  // pixels/vector
  const auto f = hn::Set(d, factor);
  const auto rgb = hn::Set(d, 0x00FFFFFFu);

  while (dest.size() >= n) {
    const auto v =
        hn::BitCast(d, hn::LoadU(d8, reinterpret_cast<uint8_t*>(dest.data())));
    const auto na = Div255(hn::Mul(hn::ShiftRight<24>(v), f));
    const auto out = hn::Or(hn::And(v, rgb), hn::ShiftLeft<24>(na));
    hn::StoreU(hn::BitCast(d8, out), d8,
               reinterpret_cast<uint8_t*>(dest.data()));
    dest = dest.subspan(n);
  }
#endif  // HWY_TARGET != HWY_SCALAR
  for (auto& pixel : dest) {
    pixel.alpha = pixel.alpha * factor / 255;
  }
}

// alpha <- alpha * mask / 255, one mask byte per pixel; BGR untouched.
void RunMultiplyAlphaMask(pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest,
                          pdfium::span<const uint8_t> mask) {
#if HWY_TARGET != HWY_SCALAR
  const hn::ScalableTag<uint32_t> d;
  const hn::ScalableTag<uint8_t> d8;
  const hn::Rebind<uint8_t, decltype(d)> d8r;  // n u8 lanes -> promote to u32
  const size_t n = hn::Lanes(d);               // pixels/vector
  const auto rgb = hn::Set(d, 0x00FFFFFFu);

  while (dest.size() >= n) {
    const auto v =
        hn::BitCast(d, hn::LoadU(d8, reinterpret_cast<uint8_t*>(dest.data())));
    const auto m = hn::PromoteTo(d, hn::LoadU(d8r, mask.data()));
    const auto na = Div255(hn::Mul(hn::ShiftRight<24>(v), m));
    const auto out = hn::Or(hn::And(v, rgb), hn::ShiftLeft<24>(na));
    hn::StoreU(hn::BitCast(d8, out), d8,
               reinterpret_cast<uint8_t*>(dest.data()));
    dest = dest.subspan(n);
    mask = mask.subspan(n);
  }
#endif  // HWY_TARGET != HWY_SCALAR
  for (auto [pixel, m] : fxcrt::Zip(dest, mask)) {
    pixel.alpha = pixel.alpha * m / 255;
  }
}

}  // namespace
}  // namespace HWY_NAMESPACE
}  // namespace fxge_dibitmap_simd
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
namespace fxge_dibitmap_simd {

HWY_EXPORT(RunMultiplyAlpha);
HWY_EXPORT(RunMultiplyAlphaMask);

// Unqualified name, in-namespace: a qualified name breaks single-target
// HWY_STATIC_DISPATCH.
void DispatchMultiplyAlpha(pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest,
                           uint32_t factor) {
  // SAFETY: dispatch indexes Highway's per-target table; no span macro form.
  UNSAFE_BUFFERS(HWY_DYNAMIC_DISPATCH(RunMultiplyAlpha)(dest, factor));
}

void DispatchMultiplyAlphaMask(pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest,
                               pdfium::span<const uint8_t> mask) {
  // SAFETY: see DispatchMultiplyAlpha().
  UNSAFE_BUFFERS(HWY_DYNAMIC_DISPATCH(RunMultiplyAlphaMask)(dest, mask));
}

}  // namespace fxge_dibitmap_simd

void MultiplyAlphaSimd(pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest_span,
                       int bitmap_alpha) {
  DCHECK_GE(bitmap_alpha, 0);
  DCHECK_LE(bitmap_alpha, 255);
  fxge_dibitmap_simd::DispatchMultiplyAlpha(
      dest_span, static_cast<uint32_t>(bitmap_alpha));
}

void MultiplyAlphaMaskSimd(pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest_span,
                           pdfium::span<const uint8_t> mask_span) {
  CHECK_LE(dest_span.size(), mask_span.size());
  fxge_dibitmap_simd::DispatchMultiplyAlphaMask(
      dest_span, mask_span.first(dest_span.size()));
}
#endif  // HWY_ONCE
