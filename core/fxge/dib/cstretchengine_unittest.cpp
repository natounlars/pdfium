// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/dib/cstretchengine.h"

#include <string.h>

#include <algorithm>
#include <map>
#include <random>
#include <utility>
#include <vector>

#include "core/fpdfapi/page/cpdf_dib.h"
#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_number.h"
#include "core/fpdfapi/parser/cpdf_stream.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/dib/cstretchengine_hwy.h"
#include "core/fxge/dib/fx_dib.h"
#include "core/fxge/dib/scanlinecomposer_iface.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

// Discovered experimentally
constexpr uint32_t kTooBigSrcLen = 20;
constexpr uint32_t kTooBigDestLen = 32 * 1024 * 1024 + 1;

// Captures the scanlines StretchVert() composes, so a test can tell a row that
// was zeroed apart from a copy of the row above it. StretchVert() composes into
// its caller through this interface only, so nothing test-only is needed to
// reach the output.
class ScanlineRecorder final : public ScanlineComposerIface {
 public:
  void ComposeScanline(int line,
                       pdfium::span<const uint8_t> scanline) override {
    rows_[line] = std::vector<uint8_t>(scanline.begin(), scanline.end());
  }

  bool SetInfo(int width,
               int height,
               FXDIB_Format src_format,
               DataVector<uint32_t> src_palette) override {
    return true;
  }

  bool HasRow(int line) const { return rows_.find(line) != rows_.end(); }

  bool RowIsAllZero(int line) const {
    auto it = rows_.find(line);
    CHECK(it != rows_.end());
    return std::ranges::all_of(it->second,
                               [](uint8_t byte) { return byte == 0; });
  }

 private:
  std::map<int, std::vector<uint8_t>> rows_;
};

uint32_t PixelWeightSum(const CStretchEngine::PixelWeight* weights) {
  uint32_t sum = 0;
  for (uint32_t weight : weights->GetWeights()) {
    sum += weight;
  }
  return sum;
}

void ExecuteOneStretchTest(int32_t dest_width,
                           int32_t src_width,
                           const FXDIB_ResampleOptions& options) {
  static constexpr uint32_t kExpectedSum = CStretchEngine::kFixedPointOne;
  CStretchEngine::WeightTable table;
  ASSERT_TRUE(table.CalculateWeights(dest_width, 0, dest_width, src_width, 0,
                                     src_width, options));
  for (int32_t i = 0; i < dest_width; ++i) {
    EXPECT_EQ(kExpectedSum, PixelWeightSum(table.GetPixelWeight(i)))
        << "for { " << src_width << ", " << dest_width << " } at " << i;
  }
}

void ExecuteOneReversedStretchTest(int32_t dest_width,
                                   int32_t src_width,
                                   const FXDIB_ResampleOptions& options) {
  static constexpr uint32_t kExpectedSum = CStretchEngine::kFixedPointOne;
  CStretchEngine::WeightTable table;
  ASSERT_TRUE(table.CalculateWeights(-dest_width, 0, dest_width, src_width, 0,
                                     src_width, options));
  for (int32_t i = 0; i < dest_width; ++i) {
    EXPECT_EQ(kExpectedSum, PixelWeightSum(table.GetPixelWeight(i)))
        << "for { " << src_width << ", " << dest_width << " } at " << i
        << " (reversed)";
  }
}

void ExecuteStretchTests(const FXDIB_ResampleOptions& options) {
  // Can't test everything, few random values chosen.
  static constexpr int32_t kDestWidths[] = {1, 2, 337, 512, 808, 2550};
  static constexpr int32_t kSrcWidths[] = {1, 2, 187, 256, 809, 1110};
  for (int32_t src_width : kSrcWidths) {
    for (int32_t dest_width : kDestWidths) {
      ExecuteOneStretchTest(dest_width, src_width, options);
      ExecuteOneReversedStretchTest(dest_width, src_width, options);
    }
  }
}

}  // namespace

TEST(CStretchEngine, OverflowInCtor) {
  FX_RECT clip_rect;
  RetainPtr<CPDF_Dictionary> dict_obj = pdfium::MakeRetain<CPDF_Dictionary>();
  dict_obj->SetNewFor<CPDF_Number>("Width", 71000);
  dict_obj->SetNewFor<CPDF_Number>("Height", 12500);
  RetainPtr<CPDF_Stream> stream =
      pdfium::MakeRetain<CPDF_Stream>(std::move(dict_obj));
  auto dib_source = pdfium::MakeRetain<CPDF_DIB>(nullptr, stream);
  EXPECT_FALSE(dib_source->Load());  // Fail to load due to dimensions.
  CStretchEngine engine(nullptr, FXDIB_Format::k8bppRgb, 500, 500, clip_rect,
                        dib_source, FXDIB_ResampleOptions());
  EXPECT_TRUE(engine.GetResampleOptionsForTest().bInterpolateBilinear);
  EXPECT_FALSE(engine.GetResampleOptionsForTest().bHalftone);
  EXPECT_FALSE(engine.GetResampleOptionsForTest().bNoSmoothing);
  EXPECT_FALSE(engine.GetResampleOptionsForTest().bLossy);
}

TEST(CStretchEngine, WeightRounding) {
  FXDIB_ResampleOptions options;
  ExecuteStretchTests(options);
}

TEST(CStretchEngine, WeightRoundingNoSmoothing) {
  FXDIB_ResampleOptions options;
  options.bNoSmoothing = true;
  ExecuteStretchTests(options);
}

TEST(CStretchEngine, WeightRoundingBilinear) {
  FXDIB_ResampleOptions options;
  options.bInterpolateBilinear = true;
  ExecuteStretchTests(options);
}

TEST(CStretchEngine, WeightRoundingNoSmoothingBilinear) {
  FXDIB_ResampleOptions options;
  options.bNoSmoothing = true;
  options.bInterpolateBilinear = true;
  ExecuteStretchTests(options);
}

TEST(CStretchEngine, ZeroLengthSrc) {
  FXDIB_ResampleOptions options;
  CStretchEngine::WeightTable table;
  ASSERT_TRUE(table.CalculateWeights(100, 0, 100, 0, 0, 0, options));
}

TEST(CStretchEngine, ZeroLengthSrcNoSmoothing) {
  FXDIB_ResampleOptions options;
  options.bNoSmoothing = true;
  CStretchEngine::WeightTable table;
  ASSERT_TRUE(table.CalculateWeights(100, 0, 100, 0, 0, 0, options));
}

TEST(CStretchEngine, ZeroLengthSrcBilinear) {
  FXDIB_ResampleOptions options;
  options.bInterpolateBilinear = true;
  CStretchEngine::WeightTable table;
  ASSERT_TRUE(table.CalculateWeights(100, 0, 100, 0, 0, 0, options));
}

TEST(CStretchEngine, ZeroLengthSrcNoSmoothingBilinear) {
  FXDIB_ResampleOptions options;
  options.bNoSmoothing = true;
  options.bInterpolateBilinear = true;
  CStretchEngine::WeightTable table;
  ASSERT_TRUE(table.CalculateWeights(100, 0, 100, 0, 0, 0, options));
}

// A source clip box that is empty in x leaves `src_max` at 0, so the
// area-average branch clamps a destination pixel's tap position from above
// against `src_max - 1`, i.e. -1. Regression test for storing that negative
// position; the degenerate entry must contribute no weight.
TEST(CStretchEngine, EmptySourceRangeDownscale) {
  FXDIB_ResampleOptions options;
  CStretchEngine::WeightTable table;
  ASSERT_TRUE(table.CalculateWeights(1, 0, 1, 100, 0, 0, options));
  EXPECT_EQ(0u, PixelWeightSum(table.GetPixelWeight(0)));
}

// Same degenerate source range, reached through the constructor rather than
// by calling CalculateWeights() directly: a horizontally mirrored
// destination whose clip box maps the source's right edge onto x == 0 leaves
// a source clip of zero width but non-zero height.
TEST(CStretchEngine, MirroredDestinationEmptySourceClip) {
  auto source = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(source->Create(100, 50, FXDIB_Format::kBgra));
  CStretchEngine engine(nullptr, FXDIB_Format::kBgra, /*dest_width=*/-100,
                        /*dest_height=*/50, FX_RECT(100, 0, 200, 50), source,
                        FXDIB_ResampleOptions());
  EXPECT_TRUE(engine.StartStretchHorz());
}

// The mirror image of the case above: here the source clip degenerates at the
// right edge, so `src_min` and `src_max` are both the source width. Clamping
// the tap position up to `src_min` would put it one past the last source
// pixel, which the horizontal pass then reads.
//
// This drives the horizontal pass directly instead of via Continue(), which
// would go on to run StretchVert() and dereference the null
// ScanlineComposerIface*. The tap position is consumed by the horizontal
// pass, so stopping there still covers the case.
TEST(CStretchEngine, EmptySourceClipAtRightEdge) {
  auto source = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(source->Create(100, 50, FXDIB_Format::kBgra));
  CStretchEngine engine(nullptr, FXDIB_Format::kBgra, /*dest_width=*/100,
                        /*dest_height=*/50, FX_RECT(100, 0, 200, 50), source,
                        FXDIB_ResampleOptions());
  ASSERT_TRUE(engine.StartStretchHorz());
  EXPECT_FALSE(engine.ContinueStretchHorz(nullptr));
}

// The vertical pass can be handed an empty tap range even when the source clip
// is not degenerate, which is the case the three tests above cannot reach --
// StartStretchHorz() rejects a zero-height source clip, so `src_min ==
// src_max` never survives to StretchVert().
//
// The geometry that does reach it: a vertically mirrored destination
// (`dest_height < 0`) whose clip box straddles the bottom edge of the
// destination. The constructor maps the clip box back to source space and then
// clamps it with `src_clip_.Intersect()`, raising `src_clip_.top` from -25 to
// 0; the per-row tap position that CalculateWeights() computes afterwards is
// not clamped the same way, so the lower destination rows land above the
// clamped clip and get `src_start = src_min`, `src_end = pixel_pos < src_min`
// -- an empty range.
//
// This matters because StretchVert()'s row-wide accumulator is allocated once
// outside the row loop and reused. A row with no taps writes nothing into it,
// so failing to zero it for that row would repeat the last row that did have
// taps. The source here is opaque white, which makes a repeated row and a
// zeroed row tell apart.
TEST(CStretchEngine, EmptySourceRangeInVerticalPass) {
  auto source = pdfium::MakeRetain<CFX_DIBitmap>();
  ASSERT_TRUE(source->Create(100, 50, FXDIB_Format::kBgr));
  source->Clear(0xffffffff);

  FXDIB_ResampleOptions options;
  options.bNoSmoothing = true;

  ScanlineRecorder recorder;
  CStretchEngine engine(&recorder, FXDIB_Format::kBgr, /*dest_width=*/100,
                        /*dest_height=*/-50, FX_RECT(0, 25, 100, 75), source,
                        options);
  ASSERT_TRUE(engine.StartStretchHorz());
  ASSERT_FALSE(engine.ContinueStretchHorz(nullptr));
  engine.StretchVert();

  // Destination rows 25..49 tap source rows 24..0 and must be opaque; the
  // clip box runs to 75, and rows 50..74 tap nothing.
  for (int line = 0; line < 25; ++line) {
    ASSERT_TRUE(recorder.HasRow(line)) << "line " << line;
    EXPECT_FALSE(recorder.RowIsAllZero(line)) << "line " << line;
  }
  for (int line = 25; line < 50; ++line) {
    ASSERT_TRUE(recorder.HasRow(line)) << "line " << line;
    EXPECT_TRUE(recorder.RowIsAllZero(line)) << "line " << line;
  }
}

TEST(CStretchEngine, ZeroLengthDest) {
  FXDIB_ResampleOptions options;
  CStretchEngine::WeightTable table;
  ASSERT_TRUE(table.CalculateWeights(0, 0, 0, 100, 0, 100, options));
}

TEST(CStretchEngine, TooManyWeights) {
  FXDIB_ResampleOptions options;
  CStretchEngine::WeightTable table;
  ASSERT_FALSE(table.CalculateWeights(kTooBigDestLen, 0, kTooBigDestLen,
                                      kTooBigSrcLen, 0, kTooBigSrcLen,
                                      options));
}

namespace {

// What one group of StretchHorzRunSimd<kBpp>() is documented to compute (see
// the comment above StretchHorzGroup), re-derived in plain scalar code rather
// than copied from the kernel: per column and channel, gather each tap's byte
// through the group's index plan (a 0xFF index reads as zero), multiply by
// the tap's weight, accumulate in uint32 with wraparound, take bits 16..23.
void ScalarGroupReference(int bpp,
                          const StretchHorzGroup& group,
                          pdfium::span<const uint8_t> window,
                          uint8_t expected[4][3]) {
  const int gathered = bpp == 1 ? 1 : 3;
  for (int k = 0; k < 4; ++k) {
    for (int c = 0; c < gathered; ++c) {
      uint32_t acc = 0;
      for (uint32_t t = 0; t < group.taps; ++t) {
        const uint8_t idx = group.idx[t][k * 4 + c];
        const uint8_t byte_val =
            idx == 0xFF ? 0 : window[group.src_byte_base + idx];
        acc += group.weights[t][k] * byte_val;
      }
      expected[k][c] = static_cast<uint8_t>(acc >> 16);
    }
  }
}

// Builds a random group of `taps` taps over a `wide` (32 byte) or narrow (16
// byte) window: every column gathers `gathered` consecutive bytes from a
// random in-window position, with a random weight in [0, 65536].
StretchHorzGroup RandomGroup(std::mt19937& rng,
                             int bpp,
                             uint32_t taps,
                             bool wide) {
  const int gathered = bpp == 1 ? 1 : 3;
  const int load_bytes = wide ? 32 : 16;
  std::uniform_int_distribution<int> pos_dist(0, load_bytes - gathered);
  std::uniform_int_distribution<uint32_t> weight_dist(0, 65536);
  StretchHorzGroup group = {};
  group.taps = taps;
  group.wide = wide;
  std::ranges::fill(group.idx[0], uint8_t{0xFF});
  std::ranges::fill(group.idx[1], uint8_t{0xFF});
  for (int k = 0; k < 4; ++k) {
    for (uint32_t t = 0; t < taps; ++t) {
      const int pos = pos_dist(rng);
      for (int c = 0; c < gathered; ++c) {
        group.idx[t][k * 4 + c] = static_cast<uint8_t>(pos + c);
      }
      group.weights[t][k] = weight_dist(rng);
    }
  }
  return group;
}

template <int kBpp>
void CheckRandomGroups(uint32_t taps, bool wide) {
  std::mt19937 rng(12345 + kBpp * 10 + taps * 2 + (wide ? 1 : 0));
  std::uniform_int_distribution<int> byte_dist(0, 255);
  const int gathered = kBpp == 1 ? 1 : 3;
  for (int iter = 0; iter < 2000; ++iter) {
    uint8_t window[32];
    for (uint8_t& b : window) {
      b = static_cast<uint8_t>(byte_dist(rng));
    }
    const StretchHorzGroup group = RandomGroup(rng, kBpp, taps, wide);
    uint8_t expected[4][3] = {};
    ScalarGroupReference(kBpp, group, window, expected);

    // 4 columns of kBpp bytes, plus padding that must stay untouched.
    uint8_t dest[20];
    std::ranges::fill(dest, uint8_t{0xAA});
    ASSERT_EQ(1u, StretchHorzRunSimd<kBpp>(pdfium::span_from_ref(group), window,
                                           dest));
    for (int k = 0; k < 4; ++k) {
      for (int c = 0; c < gathered; ++c) {
        EXPECT_EQ(expected[k][c], dest[k * kBpp + c])
            << "iter " << iter << " column " << k << " channel " << c;
      }
      if constexpr (kBpp == 4) {
        EXPECT_EQ(0xAA, dest[k * 4 + 3]) << "iter " << iter << " column " << k;
      }
    }
    for (int i = 4 * kBpp; i < 20; ++i) {
      EXPECT_EQ(0xAA, dest[i]) << "iter " << iter << " byte " << i;
    }
  }
}

// The alpha arm's per-column arithmetic (kManyBpptoManyBppWithAlpha in
// ContinueStretchHorz()), re-derived: each tap contributes weight *
// src.alpha / 255 (truncating) times the channel, the alpha channel
// accumulates that pixel weight itself, and the output alpha is bits 16..23
// of 255 times the accumulated pixel weight.
void ScalarAlphaReference(const StretchHorzGroup& group,
                          pdfium::span<const uint8_t> window,
                          uint8_t expected[4][4]) {
  for (int k = 0; k < 4; ++k) {
    uint32_t acc[4] = {};
    for (uint32_t t = 0; t < group.taps; ++t) {
      uint8_t px[4];
      for (int c = 0; c < 4; ++c) {
        const uint8_t idx = group.idx[t][k * 4 + c];
        px[c] = idx == 0xFF ? 0 : window[group.src_byte_base + idx];
      }
      const uint32_t pixel_weight = group.weights[t][k] * px[3] / 255;
      for (int c = 0; c < 3; ++c) {
        acc[c] += pixel_weight * px[c];
      }
      acc[3] += pixel_weight;
    }
    for (int c = 0; c < 3; ++c) {
      expected[k][c] = static_cast<uint8_t>(acc[c] >> 16);
    }
    expected[k][3] = static_cast<uint8_t>((255 * acc[3]) >> 16);
  }
}

void CheckRandomAlphaGroups(uint32_t taps, bool wide) {
  std::mt19937 rng(54321 + taps * 2 + (wide ? 1 : 0));
  std::uniform_int_distribution<int> byte_dist(0, 255);
  for (int iter = 0; iter < 2000; ++iter) {
    uint8_t window[32];
    for (uint8_t& b : window) {
      b = static_cast<uint8_t>(byte_dist(rng));
    }
    // A 4-byte gather per column: the alpha arm reads all of B, G, R, A, so
    // each column's position leaves room for 4 bytes inside the window.
    const int load_bytes = wide ? 32 : 16;
    std::uniform_int_distribution<int> pos_dist(0, load_bytes - 4);
    std::uniform_int_distribution<uint32_t> weight_dist(0, 65536);
    StretchHorzGroup alpha_group = {};
    alpha_group.taps = taps;
    alpha_group.wide = wide;
    std::ranges::fill(alpha_group.idx[0], uint8_t{0xFF});
    std::ranges::fill(alpha_group.idx[1], uint8_t{0xFF});
    for (int k = 0; k < 4; ++k) {
      for (uint32_t t = 0; t < taps; ++t) {
        const int pos = pos_dist(rng);
        for (int c = 0; c < 4; ++c) {
          alpha_group.idx[t][k * 4 + c] = static_cast<uint8_t>(pos + c);
        }
        alpha_group.weights[t][k] = weight_dist(rng);
      }
    }
    uint8_t expected[4][4] = {};
    ScalarAlphaReference(alpha_group, window, expected);

    uint8_t dest[20];
    std::ranges::fill(dest, uint8_t{0xAA});
    ASSERT_EQ(1u, StretchHorzRunAlphaSimd(pdfium::span_from_ref(alpha_group),
                                          window, dest));
    for (int k = 0; k < 4; ++k) {
      for (int c = 0; c < 4; ++c) {
        EXPECT_EQ(expected[k][c], dest[k * 4 + c])
            << "iter " << iter << " column " << k << " channel " << c;
      }
    }
    for (int i = 16; i < 20; ++i) {
      EXPECT_EQ(0xAA, dest[i]) << "iter " << iter << " byte " << i;
    }
  }
}

// The 1bpp-source arm's per-column arithmetic (k1BppTo8Bpp/k1BppToManyBpp
// in ContinueStretchHorz()), re-derived: a tap contributes its weight (which
// PlanHorzGroups() stores premultiplied by 255) when the bit at
// bit_shift[t][k] of the gathered byte is set, and nothing otherwise.
void ScalarBitReference(const StretchHorzGroup& group,
                        pdfium::span<const uint8_t> window,
                        uint8_t expected[4]) {
  for (int k = 0; k < 4; ++k) {
    uint32_t acc = 0;
    for (uint32_t t = 0; t < group.taps; ++t) {
      const uint8_t idx = group.idx[t][k * 4];
      const uint8_t byte_val =
          idx == 0xFF ? 0 : window[group.src_byte_base + idx];
      if ((byte_val >> group.bit_shift[t][k]) & 1u) {
        acc += group.weights[t][k];
      }
    }
    expected[k] = static_cast<uint8_t>(acc >> 16);
  }
}

void CheckRandomBitGroups(uint32_t taps, bool wide) {
  std::mt19937 rng(98765 + taps * 2 + (wide ? 1 : 0));
  std::uniform_int_distribution<int> byte_dist(0, 255);
  std::uniform_int_distribution<int> shift_dist(0, 7);
  const int load_bytes = wide ? 32 : 16;
  std::uniform_int_distribution<int> pos_dist(0, load_bytes - 1);
  std::uniform_int_distribution<uint32_t> weight_dist(0, 65536);
  for (int iter = 0; iter < 2000; ++iter) {
    uint8_t window[32];
    for (uint8_t& b : window) {
      b = static_cast<uint8_t>(byte_dist(rng));
    }
    StretchHorzGroup group = {};
    group.taps = taps;
    group.wide = wide;
    std::ranges::fill(group.idx[0], uint8_t{0xFF});
    std::ranges::fill(group.idx[1], uint8_t{0xFF});
    for (int k = 0; k < 4; ++k) {
      for (uint32_t t = 0; t < taps; ++t) {
        group.idx[t][k * 4] = static_cast<uint8_t>(pos_dist(rng));
        group.bit_shift[t][k] = static_cast<uint32_t>(shift_dist(rng));
        // Weights arrive premultiplied by 255, as PlanHorzGroups() stores
        // them for this arm.
        group.weights[t][k] = weight_dist(rng) * 255;
      }
    }
    uint8_t expected[4] = {};
    ScalarBitReference(group, window, expected);

    uint8_t dest[8];
    std::ranges::fill(dest, uint8_t{0xAA});
    ASSERT_EQ(
        1u, StretchHorzRunBitSimd(pdfium::span_from_ref(group), window, dest));
    for (int k = 0; k < 4; ++k) {
      EXPECT_EQ(expected[k], dest[k]) << "iter " << iter << " column " << k;
    }
    for (int i = 4; i < 8; ++i) {
      EXPECT_EQ(0xAA, dest[i]) << "iter " << iter << " byte " << i;
    }
  }
}

}  // namespace

TEST(CStretchEngine, HorzRunSimdMatchesScalarReference) {
  for (uint32_t taps : {1u, 2u}) {
    for (bool wide : {false, true}) {
      CheckRandomGroups<1>(taps, wide);
      CheckRandomGroups<3>(taps, wide);
      CheckRandomGroups<4>(taps, wide);
    }
  }
}

TEST(CStretchEngine, HorzRunAlphaSimdMatchesScalarReference) {
  for (uint32_t taps : {1u, 2u}) {
    for (bool wide : {false, true}) {
      CheckRandomAlphaGroups(taps, wide);
    }
  }
}

TEST(CStretchEngine, HorzRunBitSimdMatchesScalarReference) {
  for (uint32_t taps : {1u, 2u}) {
    for (bool wide : {false, true}) {
      CheckRandomBitGroups(taps, wide);
    }
  }
}

// The run contract: consecutive groups (dest_col stepping by 4) are all
// processed by one call, each writing 4 * kBpp bytes further along, and the
// first gap ends the run. Every group here is one identity tap (weight
// 65536) over bytes 0..11 of the window, so each processed group must equal
// the window's first 12 bytes, and nothing after the gap may be written.
TEST(CStretchEngine, HorzRunSimdStopsAtGap) {
  uint8_t window[16];
  for (int i = 0; i < 16; ++i) {
    window[i] = static_cast<uint8_t>(0x10 + i);
  }
  for (uint32_t gap_at = 1; gap_at <= 3; ++gap_at) {
    StretchHorzGroup run[4] = {};
    for (uint32_t j = 0; j < 4; ++j) {
      run[j].dest_col = 4 * j + (j >= gap_at ? 4 : 0);
      run[j].taps = 1;
      std::ranges::fill(run[j].idx[0], uint8_t{0xFF});
      std::ranges::fill(run[j].idx[1], uint8_t{0xFF});
      for (int k = 0; k < 4; ++k) {
        for (int c = 0; c < 3; ++c) {
          run[j].idx[0][k * 4 + c] = static_cast<uint8_t>(k * 3 + c);
        }
        run[j].weights[0][k] = CStretchEngine::kFixedPointOne;
      }
    }
    uint8_t dest[48];
    std::ranges::fill(dest, uint8_t{0xAA});
    EXPECT_EQ(gap_at, StretchHorzRunSimd<3>(run, window, dest));
    for (uint32_t j = 0; j < gap_at; ++j) {
      EXPECT_EQ(0, memcmp(dest + 12 * j, window, 12)) << "group " << j;
    }
    for (size_t i = 12 * gap_at; i < sizeof(dest); ++i) {
      EXPECT_EQ(0xAA, dest[i]) << "gap_at " << gap_at << " byte " << i;
    }
  }
}
