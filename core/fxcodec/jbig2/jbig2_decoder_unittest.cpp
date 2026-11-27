// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/jbig2/jbig2_decoder.h"

#include <array>

#include "core/fxcodec/jbig2/jbig2_document_context.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace fxcodec {
namespace {

using ::testing::ElementsAre;

// An embedded 9x2 page with black as its default pixel and no regions.
constexpr uint8_t kStream[] = {
    0, 0, 0, 1, 48, 0, 1, 0, 0, 0, 19,  // Page information header.
    0, 0, 0, 9, 0,  0, 0, 2,            // Width and height.
    0, 0, 0, 0, 0,  0, 0, 0,            // Resolution.
    4, 0, 0,                            // Flags and striping.
    0, 0, 0, 2, 49, 0, 1, 0, 0, 0, 0,   // End of page.
};

TEST(Jbig2DecoderTest, DecodesEmbeddedPageWithPitchedRows) {
  Jbig2Context context;
  JBig2_DocumentContext document;
  alignas(uint32_t) std::array<uint8_t, 9> dest = {};
  dest.back() = 0x5a;

  ASSERT_EQ(FXCODEC_STATUS::kDecodeFinished,
            Jbig2Decoder::StartDecode(&context, &document, 9, 2, kStream, 0, {},
                                      0, dest, 4, nullptr, false));
#if defined(PDF_ENABLE_RUST_JBIG2)
  EXPECT_THAT(dest,
              ElementsAre(0, 0x7f, 0xff, 0xff, 0, 0x7f, 0xff, 0xff, 0x5a));
#else
  EXPECT_THAT(dest, ElementsAre(0, 0, 0, 0, 0, 0, 0, 0, 0x5a));
#endif
}

TEST(Jbig2DecoderTest, ClipsToSmallerCanvas) {
  Jbig2Context context;
  JBig2_DocumentContext document;
  alignas(uint32_t) std::array<uint8_t, 5> dest = {};
  dest.back() = 0x5a;

  ASSERT_EQ(FXCODEC_STATUS::kDecodeFinished,
            Jbig2Decoder::StartDecode(&context, &document, 5, 1, kStream, 0, {},
                                      0, dest, 4, nullptr, false));
#if defined(PDF_ENABLE_RUST_JBIG2)
  EXPECT_THAT(dest, ElementsAre(0x07, 0xff, 0xff, 0xff, 0x5a));
#else
  EXPECT_THAT(dest, ElementsAre(0, 0, 0, 0, 0x5a));
#endif
}

#if defined(PDF_ENABLE_RUST_JBIG2)
TEST(Jbig2DecoderTest, FillsUncoveredCanvasPixelsAndPadding) {
  Jbig2Context context;
  JBig2_DocumentContext document;
  alignas(uint32_t) std::array<uint8_t, 12> dest = {};

  ASSERT_EQ(FXCODEC_STATUS::kDecodeFinished,
            Jbig2Decoder::StartDecode(&context, &document, 10, 3, kStream, 0,
                                      {}, 0, dest, 4, nullptr, false));
  EXPECT_THAT(dest, ElementsAre(0, 0x7f, 0xff, 0xff, 0, 0x7f, 0xff, 0xff, 0xff,
                                0xff, 0xff, 0xff));
}
#endif

}  // namespace
}  // namespace fxcodec
