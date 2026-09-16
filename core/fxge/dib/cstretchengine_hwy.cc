// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/dib/cstretchengine_hwy.h"

#include <string.h>

#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "core/fxge/dib/cstretchengine_hwy.cc"
#include "hwy/foreach_target.h"  // IWYU pragma: keep

#include "hwy/highway.h"

HWY_BEFORE_NAMESPACE();
namespace fxge_stretch_simd {
namespace HWY_NAMESPACE {
namespace {

namespace hn = hwy::HWY_NAMESPACE;

using D8 = hn::Full128<uint8_t>;
using D32 = hn::Full128<uint32_t>;

// Gathers one tap's four columns' worth of source bytes into 32-bit lanes,
// zero-extended, per the group's precomputed index plan. `idx` is 16 lane
// indices; unused lanes are the 0xFF sentinel PlanHorzGroups() fills, which
// must read back as zero.
//
// For the narrow (16-byte window) case a single TableLookupBytesOr0 does
// this directly: valid indices are in [0, 16), the sentinel is 0xFF (bit 7
// set), and Or0's contract guarantees zero exactly there.
//
// For the wide (32-byte, two 16-byte table halves) case, Highway's portable
// contract only guarantees a zero when the index's bit 7 is set; indices in
// [16, 128) are implementation-defined. So the low-table lookup needs its
// indices explicitly masked to either the true value (< 16) or 0x80. The
// high-table lookup does not: `idx - 16` wraps every index outside [16, 32)
// -- values below 16, and the 0xFF sentinel -- into [0x80, 0xFF], which is
// already Or0-safe, while valid indices in [16, 32) land correctly in
// [0, 16).
template <bool kWide>
inline hn::Vec<D8> Gather(D8 d8,
                          const uint8_t* window_bytes,
                          const uint8_t idx[16]) {
  const auto raw_idx = hn::LoadU(d8, idx);
  if constexpr (kWide) {
    const auto table_lo = hn::LoadU(d8, window_bytes);
    const auto table_hi = hn::LoadU(d8, window_bytes + 16);
    const auto idx_lo = hn::IfThenElse(hn::Lt(raw_idx, hn::Set(d8, 16)),
                                       raw_idx, hn::Set(d8, 0x80));
    const auto idx_hi = hn::Sub(raw_idx, hn::Set(d8, 16));
    return hn::Or(hn::TableLookupBytesOr0(table_lo, idx_lo),
                  hn::TableLookupBytesOr0(table_hi, idx_hi));
  } else {
    const auto table = hn::LoadU(d8, window_bytes);
    return hn::TableLookupBytesOr0(table, raw_idx);
  }
}

// Exactly the scalar arithmetic the per-column path performs: gather,
// multiply by the tap weight, accumulate across taps in uint32 with
// wraparound, then (acc >> 16) & 0xFF is CStretchEngine::PixelFromFixed().
template <int kBpp, int kTaps, bool kWide>
inline void DoGroupImpl(const StretchHorzGroup& group,
                        const uint8_t* window_bytes,
                        uint8_t* dest_bytes) {
  const D8 d8;
  const D32 d32;
  const uint8_t* src = window_bytes + group.src_byte_base;

  const auto p0 = hn::BitCast(d32, Gather<kWide>(d8, src, group.idx[0]));
  const auto w0 = hn::LoadU(d32, group.weights[0]);
  const auto m255 = hn::Set(d32, 0xFF);

  hn::Vec<D32> b{};
  hn::Vec<D32> g{};
  hn::Vec<D32> r{};
  if constexpr (kBpp == 1) {
    b = hn::Mul(p0, w0);
  } else {
    b = hn::Mul(hn::And(p0, m255), w0);
    g = hn::Mul(hn::And(hn::ShiftRight<8>(p0), m255), w0);
    r = hn::Mul(hn::ShiftRight<16>(p0), w0);
  }

  if constexpr (kTaps == 2) {
    const auto p1 = hn::BitCast(d32, Gather<kWide>(d8, src, group.idx[1]));
    const auto w1 = hn::LoadU(d32, group.weights[1]);
    if constexpr (kBpp == 1) {
      b = hn::Add(b, hn::Mul(p1, w1));
    } else {
      b = hn::Add(b, hn::Mul(hn::And(p1, m255), w1));
      g = hn::Add(g, hn::Mul(hn::And(hn::ShiftRight<8>(p1), m255), w1));
      r = hn::Add(r, hn::Mul(hn::ShiftRight<16>(p1), w1));
    }
  }

  // (acc >> 16) & 0xFF is PixelFromFixed(); the mask also satisfies
  // U8FromU32's precondition that lanes are already in [0, 256).
  const auto b16 = hn::And(hn::ShiftRight<16>(b), m255);

  // A single if-constexpr/else chain: code after an early return inside one
  // arm of `if constexpr` is still instantiated for every kBpp, so the
  // kBpp == 4 arm's static_assert would otherwise fire for kBpp == 1 too.
  if constexpr (kBpp == 1) {
    const hn::Full32<uint8_t> d8x4;
    hn::StoreU(hn::U8FromU32(b16), d8x4, dest_bytes);
  } else {
    const auto g16 = hn::And(hn::ShiftRight<16>(g), m255);
    const auto r16 = hn::And(hn::ShiftRight<16>(r), m255);
    // Each 32-bit lane becomes one column's B | G << 8 | R << 16, which in
    // memory is the destination's B, G, R byte order -- the same
    // little-endian lane layout the gather's BitCast to 32-bit lanes above
    // already relies on for splitting the channels out.
    const auto bgr =
        hn::Or(hn::Or(b16, hn::ShiftLeft<8>(g16)), hn::ShiftLeft<16>(r16));
    if constexpr (kBpp == 3) {
      // Drop each lane's zero 4th byte: the 4 columns' 12 payload bytes end
      // up in the vector's first 12 bytes, stored as 8 + 4 so that nothing is
      // written past the 12 bytes the group owns.
      static constexpr uint8_t kPack[16] = {
          0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14, 0x80, 0x80, 0x80, 0x80};
      const auto packed =
          hn::TableLookupBytesOr0(hn::BitCast(d8, bgr), hn::LoadU(d8, kPack));
      const hn::Half<D8> d8x8;
      hn::StoreU(hn::LowerHalf(d8x8, packed), d8x8, dest_bytes);
      const uint32_t tail = hn::ExtractLane(hn::BitCast(d32, packed), 2);
      memcpy(dest_bytes + 8, &tail, 4);
    } else {
      static_assert(kBpp == 4);
      // Byte 3 (alpha/padding) is left untouched, matching the per-column
      // path: the 16 bytes are written back with their current 4th bytes.
      const auto old = hn::BitCast(d32, hn::LoadU(d8, dest_bytes));
      const auto out = hn::Or(hn::And(old, hn::Set(d32, 0xFF000000u)), bgr);
      hn::StoreU(hn::BitCast(d8, out), d8, dest_bytes);
    }
  }
}

// Chooses among the 4 (taps, wide) instantiations of DoGroupImpl<kBpp, ...>
// once per group of 4 columns -- not once per column, so this one small
// branch is negligible next to the gather and multiply-accumulate it
// selects.
template <int kBpp>
inline void DoGroup(const StretchHorzGroup& group,
                    const uint8_t* window_bytes,
                    uint8_t* dest_bytes) {
  if (group.taps == 1) {
    if (group.wide) {
      DoGroupImpl<kBpp, 1, true>(group, window_bytes, dest_bytes);
    } else {
      DoGroupImpl<kBpp, 1, false>(group, window_bytes, dest_bytes);
    }
  } else {
    if (group.wide) {
      DoGroupImpl<kBpp, 2, true>(group, window_bytes, dest_bytes);
    } else {
      DoGroupImpl<kBpp, 2, false>(group, window_bytes, dest_bytes);
    }
  }
}

// Same shape as DoGroupImpl, for the alpha arm: source and destination are
// always 4-byte BGRA, and each tap's contribution is weighted by
// `weight * src.alpha / 255`, not just `weight` -- a per-lane divide that
// depends on the gathered source alpha, so it can't be folded into the
// precomputed per-tap weight the non-alpha kernel uses. `Div` is exact
// truncating unsigned division, matching the scalar path's
// `weight * src.alpha / 255` bit for bit; the divisor (255) is never zero,
// so Div's only implementation-defined case never applies here.
template <int kTaps, bool kWide>
inline void DoGroupAlphaImpl(const StretchHorzGroup& group,
                             const uint8_t* window_bytes,
                             uint8_t* dest_bytes) {
  const D8 d8;
  const D32 d32;
  const uint8_t* src = window_bytes + group.src_byte_base;
  const auto m255 = hn::Set(d32, 0xFF);
  const auto k255 = hn::Set(d32, 255);

  const auto p0 = hn::BitCast(d32, Gather<kWide>(d8, src, group.idx[0]));
  const auto w0 = hn::LoadU(d32, group.weights[0]);
  const auto alpha0 = hn::ShiftRight<24>(p0);
  const auto pw0 = hn::Div(hn::Mul(w0, alpha0), k255);
  auto b = hn::Mul(pw0, hn::And(p0, m255));
  auto g = hn::Mul(pw0, hn::And(hn::ShiftRight<8>(p0), m255));
  auto r = hn::Mul(pw0, hn::And(hn::ShiftRight<16>(p0), m255));
  auto a = pw0;

  if constexpr (kTaps == 2) {
    const auto p1 = hn::BitCast(d32, Gather<kWide>(d8, src, group.idx[1]));
    const auto w1 = hn::LoadU(d32, group.weights[1]);
    const auto alpha1 = hn::ShiftRight<24>(p1);
    const auto pw1 = hn::Div(hn::Mul(w1, alpha1), k255);
    b = hn::Add(b, hn::Mul(pw1, hn::And(p1, m255)));
    g = hn::Add(g, hn::Mul(pw1, hn::And(hn::ShiftRight<8>(p1), m255)));
    r = hn::Add(r, hn::Mul(pw1, hn::And(hn::ShiftRight<16>(p1), m255)));
    a = hn::Add(a, pw1);
  }

  // Matches the scalar path: blue/green/red are PixelFromFixed() of the
  // accumulated `pixel_weight * channel`; alpha is PixelFromFixed() of
  // `255 * accumulated pixel_weight` (the earlier /255 divides are folded
  // back out here, the same as the per-column loop does).
  // Each 32-bit lane becomes one column's B | G << 8 | R << 16 | A << 24,
  // the destination's BGRA byte order in memory (little-endian lanes, as the
  // gather's BitCast above already assumes), so the 4 columns are one
  // 16-byte store.
  const auto b16 = hn::And(hn::ShiftRight<16>(b), m255);
  const auto g16 = hn::And(hn::ShiftRight<16>(g), m255);
  const auto r16 = hn::And(hn::ShiftRight<16>(r), m255);
  const auto a16 = hn::And(hn::ShiftRight<16>(hn::Mul(a, k255)), m255);
  const auto bgra =
      hn::Or(hn::Or(b16, hn::ShiftLeft<8>(g16)),
             hn::Or(hn::ShiftLeft<16>(r16), hn::ShiftLeft<24>(a16)));
  hn::StoreU(hn::BitCast(d8, bgra), d8, dest_bytes);
}

inline void DoGroupAlpha(const StretchHorzGroup& group,
                         const uint8_t* window_bytes,
                         uint8_t* dest_bytes) {
  if (group.taps == 1) {
    if (group.wide) {
      DoGroupAlphaImpl<1, true>(group, window_bytes, dest_bytes);
    } else {
      DoGroupAlphaImpl<1, false>(group, window_bytes, dest_bytes);
    }
  } else {
    if (group.wide) {
      DoGroupAlphaImpl<2, true>(group, window_bytes, dest_bytes);
    } else {
      DoGroupAlphaImpl<2, false>(group, window_bytes, dest_bytes);
    }
  }
}

// For k1BppTo8Bpp/k1BppToManyBpp: the source is 1 bit per pixel, so each
// tap gathers one byte (like kBpp == 1 above) but then needs one specific
// bit out of it, at a position that differs per column -- group.bit_shift
// records it as a per-lane right-shift amount. `p0 >> shift0` is Highway's
// portable per-lane variable shift (a real vector instruction on NEON and
// SSE4+/AVX2, not a scalar fallback); ANDing with 1 isolates the bit, and
// group.weights was already precomputed as weight*255, so multiplying by
// the 0/1 bit is exactly the per-column path's branch, without a branch.
template <int kTaps, bool kWide>
inline void DoGroupBitImpl(const StretchHorzGroup& group,
                           const uint8_t* window_bytes,
                           uint8_t* dest_bytes) {
  const D8 d8;
  const D32 d32;
  const uint8_t* src = window_bytes + group.src_byte_base;
  const auto one = hn::Set(d32, 1);

  const auto byte0 = hn::BitCast(d32, Gather<kWide>(d8, src, group.idx[0]));
  const auto shift0 = hn::LoadU(d32, group.bit_shift[0]);
  const auto bit0 = hn::And(byte0 >> shift0, one);
  const auto w0 = hn::LoadU(d32, group.weights[0]);
  auto b = hn::Mul(bit0, w0);

  if constexpr (kTaps == 2) {
    const auto byte1 = hn::BitCast(d32, Gather<kWide>(d8, src, group.idx[1]));
    const auto shift1 = hn::LoadU(d32, group.bit_shift[1]);
    const auto bit1 = hn::And(byte1 >> shift1, one);
    const auto w1 = hn::LoadU(d32, group.weights[1]);
    b = hn::Add(b, hn::Mul(bit1, w1));
  }

  const auto m255 = hn::Set(d32, 0xFF);
  const auto b8 = hn::U8FromU32(hn::And(hn::ShiftRight<16>(b), m255));
  const hn::Full32<uint8_t> d8x4;
  hn::StoreU(b8, d8x4, dest_bytes);
}

inline void DoGroupBit(const StretchHorzGroup& group,
                       const uint8_t* window_bytes,
                       uint8_t* dest_bytes) {
  if (group.taps == 1) {
    if (group.wide) {
      DoGroupBitImpl<1, true>(group, window_bytes, dest_bytes);
    } else {
      DoGroupBitImpl<1, false>(group, window_bytes, dest_bytes);
    }
  } else {
    if (group.wide) {
      DoGroupBitImpl<2, true>(group, window_bytes, dest_bytes);
    } else {
      DoGroupBitImpl<2, false>(group, window_bytes, dest_bytes);
    }
  }
}

// Runs `do_group` over the maximal run of consecutive groups at the start of
// `groups`: the first group, then each following one whose dest_col is the
// previous group's plus 4, so each writes kDestBytes further along. Returns
// how many groups that was (at least 1; `count` is at least 1). Keeping this
// loop here, rather than dispatching once per group from
// ContinueStretchHorz(), makes the runtime target selection and the call a
// per-run cost instead of a per-4-columns one: a full-width run of an
// unclipped bilinear row is hundreds of groups.
template <int kDestBytes, typename DoGroupFn>
inline size_t DoRun(const StretchHorzGroup* groups,
                    size_t count,
                    const uint8_t* window_bytes,
                    uint8_t* dest_bytes,
                    DoGroupFn do_group) {
  size_t i = 0;
  uint32_t col = groups[0].dest_col;
  do {
    do_group(groups[i], window_bytes, dest_bytes);
    dest_bytes += kDestBytes;
    col += 4;
    ++i;
  } while (i < count && groups[i].dest_col == col);
  return i;
}

size_t RunBpp1(const StretchHorzGroup* groups,
               size_t count,
               const uint8_t* window_bytes,
               uint8_t* dest_bytes) {
  return DoRun<4>(groups, count, window_bytes, dest_bytes, DoGroup<1>);
}
size_t RunBpp3(const StretchHorzGroup* groups,
               size_t count,
               const uint8_t* window_bytes,
               uint8_t* dest_bytes) {
  return DoRun<12>(groups, count, window_bytes, dest_bytes, DoGroup<3>);
}
size_t RunBpp4(const StretchHorzGroup* groups,
               size_t count,
               const uint8_t* window_bytes,
               uint8_t* dest_bytes) {
  return DoRun<16>(groups, count, window_bytes, dest_bytes, DoGroup<4>);
}
size_t RunAlpha(const StretchHorzGroup* groups,
                size_t count,
                const uint8_t* window_bytes,
                uint8_t* dest_bytes) {
  return DoRun<16>(groups, count, window_bytes, dest_bytes, DoGroupAlpha);
}
size_t RunBit(const StretchHorzGroup* groups,
              size_t count,
              const uint8_t* window_bytes,
              uint8_t* dest_bytes) {
  return DoRun<4>(groups, count, window_bytes, dest_bytes, DoGroupBit);
}

}  // namespace
}  // namespace HWY_NAMESPACE
}  // namespace fxge_stretch_simd
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
namespace fxge_stretch_simd {

HWY_EXPORT(RunBpp1);
HWY_EXPORT(RunBpp3);
HWY_EXPORT(RunBpp4);
HWY_EXPORT(RunAlpha);
HWY_EXPORT(RunBit);

}  // namespace fxge_stretch_simd

template <>
size_t StretchHorzRunSimd<1>(pdfium::span<const StretchHorzGroup> groups,
                             const uint8_t* window_bytes,
                             uint8_t* dest_bytes) {
  return HWY_DYNAMIC_DISPATCH(fxge_stretch_simd::RunBpp1)(
      groups.data(), groups.size(), window_bytes, dest_bytes);
}
template <>
size_t StretchHorzRunSimd<3>(pdfium::span<const StretchHorzGroup> groups,
                             const uint8_t* window_bytes,
                             uint8_t* dest_bytes) {
  return HWY_DYNAMIC_DISPATCH(fxge_stretch_simd::RunBpp3)(
      groups.data(), groups.size(), window_bytes, dest_bytes);
}
template <>
size_t StretchHorzRunSimd<4>(pdfium::span<const StretchHorzGroup> groups,
                             const uint8_t* window_bytes,
                             uint8_t* dest_bytes) {
  return HWY_DYNAMIC_DISPATCH(fxge_stretch_simd::RunBpp4)(
      groups.data(), groups.size(), window_bytes, dest_bytes);
}
size_t StretchHorzRunAlphaSimd(pdfium::span<const StretchHorzGroup> groups,
                               const uint8_t* window_bytes,
                               uint8_t* dest_bytes) {
  return HWY_DYNAMIC_DISPATCH(fxge_stretch_simd::RunAlpha)(
      groups.data(), groups.size(), window_bytes, dest_bytes);
}
size_t StretchHorzRunBitSimd(pdfium::span<const StretchHorzGroup> groups,
                             const uint8_t* window_bytes,
                             uint8_t* dest_bytes) {
  return HWY_DYNAMIC_DISPATCH(fxge_stretch_simd::RunBit)(
      groups.data(), groups.size(), window_bytes, dest_bytes);
}
#endif  // HWY_ONCE
