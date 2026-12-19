// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/page/cpdf_pageobjectholder.h"

#include <math.h>

#include <algorithm>
#include <array>
#include <limits>
#include <vector>

#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/fx_extension.h"
#include "core/fxcrt/retain_ptr.h"
#include "testing/gtest/include/gtest/gtest.h"

bool SafeCompare(const float& x, const float& y) {
  return FXSYS_SafeLT(x, y);
}

// See https://crbug.com/852273
TEST(CPDFPageObjectHolder, GraphicsDataAsKey) {
  const float fMin = std::numeric_limits<float>::min();
  const float fMax = std::numeric_limits<float>::max();
  const float fInf = std::numeric_limits<float>::infinity();
  const float fNan = std::numeric_limits<float>::quiet_NaN();

  // Verify self-comparisions.
  for (float c1 : {fMin, 1.0f, 2.0f, fMax, fInf, fNan}) {
    for (float c2 : {fMin, 1.0f, 2.0f, fMax, fInf, fNan}) {
      for (BlendMode c3 : {BlendMode::kMultiply, BlendMode::kScreen}) {
        EXPECT_FALSE(GraphicsData({c1, c2, c3}) < GraphicsData({c1, c2, c3}));
      }
    }
  }

  // Validate the documented sort order.
  std::vector<float> data = {fMax, fInf, fNan, fMin};
  std::sort(data.begin(), data.end(), SafeCompare);
  EXPECT_EQ(data[0], fMin);
  EXPECT_EQ(data[1], fMax);
  EXPECT_EQ(data[2], fInf);
  EXPECT_EQ(isnan(data[3]), isnan(fNan));

  std::map<GraphicsData, int> graphics_map;

  // Insert in reverse index permuted order.
  size_t x = 0;
  for (BlendMode c3 : {BlendMode::kScreen, BlendMode::kMultiply}) {
    for (float c2 : {fNan, fInf, fMax, 2.0f, 1.0f, fMin}) {
      for (float c1 : {fNan, fInf, fMax, 2.0f, 1.0f, fMin}) {
        graphics_map[{c1, c2, c3}] = x++;
      }
    }
  }
  EXPECT_EQ(72u, x);
  EXPECT_EQ(72u, graphics_map.size());

  // clang-format off
  std::array<const int, 72> expected = {
      71, 35, 65, 29, 59, 23, 53, 17, 47, 11, 41, 5,
      70, 34, 64, 28, 58, 22, 52, 16, 46, 10, 40, 4,
      69, 33, 63, 27, 57, 21, 51, 15, 45, 9,  39, 3,
      68, 32, 62, 26, 56, 20, 50, 14, 44, 8,  38, 2,
      67, 31, 61, 25, 55, 19, 49, 13, 43, 7,  37, 1,
      66, 30, 60, 24, 54, 18, 48, 12, 42, 6,  36, 0
  };
  // clang-format on

  x = 0;
  for (const auto& item : graphics_map) {
    EXPECT_EQ(expected[x], item.second) << " for position " << x;
    ++x;
  }
  EXPECT_EQ(72u, x);

  // Erase in forward index permuted order.
  for (BlendMode c3 : {BlendMode::kMultiply, BlendMode::kScreen}) {
    for (float c2 : {fMin, 1.0f, 2.0f, fMax, fInf, fNan}) {
      for (float c1 : {fMin, 1.0f, 2.0f, fMax, fInf, fNan}) {
        graphics_map.erase({c1, c2, c3});
      }
    }
  }
  EXPECT_EQ(0u, graphics_map.size());
}

TEST(CPDFPageObjectHolder, OnStreamGenerated) {
  auto dict = pdfium::MakeRetain<CPDF_Dictionary>();
  CPDF_PageObjectHolder holder(nullptr, dict, nullptr, nullptr);

  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());

  // Balanced stream starting with "q".
  holder.OnStreamGenerated(
      0, ByteStringView("q 10 5 3 25 re f Q\n").unsigned_span());
  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());

  // Stream with unmatched "q" operators.
  holder.OnStreamGenerated(
      0, ByteStringView("q 10 5 3 25 re f q\n").unsigned_span());
  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(2u, holder.GetUnmatchedGraphicsStateSaveCount());

  // Appended restore stream balances the unmatched "q" operators.
  holder.OnStreamGenerated(1, ByteStringView("Q\nQ\n").unsigned_span());
  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());

  // Excess "Q" when stack is empty is ignored, so the trailing "q" stays
  // unmatched.
  holder.OnStreamGenerated(0, ByteStringView("q Q Q q\n").unsigned_span());
  holder.OnStreamGenerated(1, {});
  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(1u, holder.GetUnmatchedGraphicsStateSaveCount());

  // Removing an earlier unmatched "q" stream preserves per-stream counts in
  // subsequent streams.
  holder.OnStreamGenerated(0, ByteStringView("q\n").unsigned_span());
  holder.OnStreamGenerated(1, ByteStringView("q Q Q q\n").unsigned_span());
  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(1u, holder.GetUnmatchedGraphicsStateSaveCount());
  holder.OnStreamsRemoved({{1, 0}});
  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(1u, holder.GetUnmatchedGraphicsStateSaveCount());

  // Bottom-level operator after a balanced "q ... Q" needs a leading "q".
  holder.OnStreamGenerated(
      0, ByteStringView("q 10 5 3 25 re f Q -100 Tz\n").unsigned_span());
  EXPECT_EQ(1u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());

  // Bottom-level operator followed by an excess "Q" needs 1 leading "q", which
  // the trailing "Q" then matches.
  holder.OnStreamGenerated(0, ByteStringView("-100 Tz Q\n").unsigned_span());
  EXPECT_EQ(1u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());
  holder.OnGraphicsStateSaveStreamPrepended(1);
  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());
  holder.OnStreamsRemoved({});

  // Excess "Q" before a bottom-level operator needs 2 leading "q" operators so
  // the operator stays protected after the excess "Q".
  holder.OnStreamGenerated(0, ByteStringView("Q -100 Tz\n").unsigned_span());
  EXPECT_EQ(2u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());
  holder.OnGraphicsStateSaveStreamPrepended(2);
  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(1u, holder.GetUnmatchedGraphicsStateSaveCount());
  holder.OnStreamsRemoved({});

  // Excess "Q" in stream 0 before a bottom-level operator in stream 1 also
  // needs 2 leading "q" operators.
  holder.OnStreamGenerated(0, ByteStringView("q Q Q\n").unsigned_span());
  holder.OnStreamGenerated(1, ByteStringView("-100 Tz\n").unsigned_span());
  EXPECT_EQ(2u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());
  holder.OnStreamsRemoved({});

  // Non-keyword "q"/"Q" tokens (strings, names, comments) are ignored.
  holder.OnStreamGenerated(
      0, ByteStringView("(q) /Q % q\n-100 Tz\n").unsigned_span());
  EXPECT_EQ(1u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());

  // Replacing stream 0 with an empty stream erases its entry.
  holder.OnStreamGenerated(0, {});
  EXPECT_EQ(0u, holder.GetLeadingGraphicsStateSaveCount());
  EXPECT_EQ(0u, holder.GetUnmatchedGraphicsStateSaveCount());
}
