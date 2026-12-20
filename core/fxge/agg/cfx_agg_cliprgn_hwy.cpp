// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/agg/cfx_agg_cliprgn_hwy.h"

#include <stddef.h>
#include <stdint.h>

#include "core/fxcrt/check_op.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/zip.h"

#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "core/fxge/agg/cfx_agg_cliprgn_hwy.cpp"
#include "third_party/highway/src/hwy/foreach_target.h"  // IWYU pragma: keep

#include "third_party/highway/src/hwy/highway.h"

HWY_BEFORE_NAMESPACE();
namespace pdfium::agg_clip_simd {
namespace HWY_NAMESPACE {
namespace {

namespace hn = hwy::HWY_NAMESPACE;

#if HWY_TARGET != HWY_SCALAR
using ByteTag = hn::ScalableTag<uint8_t>;

HWY_INLINE void StoreWhiteBlock(pdfium::span<uint8_t> block) {
  const ByteTag d8;
  const auto white = hn::Set(d8, 255);
  for (size_t index = 0; index < 4; ++index) {
    hn::StoreU(white, d8, block.take_first(hn::Lanes(d8)).data());
  }
}

HWY_INLINE void BlendVector(hn::Vec<ByteTag> coverage, uint8_t* dest) {
  const ByteTag d8;
  const auto white = hn::Set(d8, 255);
  const auto back = hn::LoadU(d8, dest);
  const auto blended =
      hn::Add(back, hn::MulHigh(hn::Sub(white, back), coverage));
  hn::StoreU(hn::IfThenElse(hn::Eq(coverage, white), white, blended), d8, dest);
}
#endif

void RunBlendClipMaskSpan(pdfium::span<const uint8_t> input,
                          pdfium::span<uint8_t> output) {
  auto covers = input;
  auto dest = output.first(covers.size());
#if HWY_TARGET != HWY_SCALAR
  const ByteTag d8;
  const size_t lanes = hn::Lanes(d8);
  const auto white = hn::Set(d8, 255);
  while (covers.size() >= 4 * lanes) {
    const auto first = hn::LoadU(d8, covers.take_first(lanes).data());
    const auto second = hn::LoadU(d8, covers.take_first(lanes).data());
    const auto third = hn::LoadU(d8, covers.take_first(lanes).data());
    const auto fourth = hn::LoadU(d8, covers.take_first(lanes).data());
    const auto block = hn::And(hn::And(first, second), hn::And(third, fourth));
    auto pixels = dest.take_first(4 * lanes);
    if (hn::AllTrue(d8, hn::Eq(block, white))) {
      StoreWhiteBlock(pixels);
    } else {
      BlendVector(first, pixels.take_first(lanes).data());
      BlendVector(second, pixels.take_first(lanes).data());
      BlendVector(third, pixels.take_first(lanes).data());
      BlendVector(fourth, pixels.take_first(lanes).data());
    }
  }
  while (covers.size() >= lanes) {
    const auto coverage = hn::LoadU(d8, covers.take_first(lanes).data());
    auto pixels = dest.take_first(lanes);
    if (hn::AllTrue(d8, hn::Eq(coverage, white))) {
      hn::StoreU(white, d8, pixels.data());
    } else {
      BlendVector(coverage, pixels.data());
    }
  }
#endif  // HWY_TARGET != HWY_SCALAR
  for (auto [coverage, back] : fxcrt::Zip(covers, dest)) {
    back = coverage == 255 ? 255 : back + ((255 - back) * coverage >> 8);
  }
}

}  // namespace
}  // namespace HWY_NAMESPACE
}  // namespace pdfium::agg_clip_simd
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
namespace pdfium::agg_clip_simd {

HWY_EXPORT(RunBlendClipMaskSpan);

void DispatchBlendClipMaskSpan(pdfium::span<const uint8_t> covers,
                               pdfium::span<uint8_t> dest) {
  // SAFETY: Highway dispatch indexes its per-target function table.
  UNSAFE_BUFFERS(HWY_DYNAMIC_DISPATCH(RunBlendClipMaskSpan)(covers, dest));
}

}  // namespace pdfium::agg_clip_simd

namespace pdfium {

void BlendClipMaskSpanSimd(pdfium::span<const uint8_t> covers,
                           pdfium::span<uint8_t> dest) {
  CHECK_LE(covers.size(), dest.size());
  agg_clip_simd::DispatchBlendClipMaskSpan(covers, dest);
}

}  // namespace pdfium
#endif  // HWY_ONCE
