// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/cpdf_rust_syntax_parser.h"

#include <limits>

#include "core/fpdfapi/parser/cpdf_syntax_parser.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/cfx_read_only_span_stream.h"
#include "core/fxcrt/span.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

using testing::ElementsAre;
using testing::IsEmpty;

TEST(RustSyntaxParserTest, ReadHexString) {
  {
    // Empty string.
    CPDF_RustSyntaxParser parser(pdfium::span<const uint8_t>(), 0);
    EXPECT_THAT(parser.ReadHexString(), IsEmpty());
    EXPECT_EQ(0, parser.GetPos());
  }
  {
    // Blank string.
    static const char data[] = "  ";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), IsEmpty());
    EXPECT_EQ(2, parser.GetPos());
  }
  {
    // Skips unknown characters.
    static const char data[] = "z12b";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0x12, 0xb0));
    EXPECT_EQ(4, parser.GetPos());
  }
  {
    // Skips unknown characters.
    static const char data[] = "*<&*#$^&@1";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0x10));
    EXPECT_EQ(10, parser.GetPos());
  }
  {
    // Skips unknown characters.
    static const char data[] = "\x80zab";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0xab));
    EXPECT_EQ(4, parser.GetPos());
  }
  {
    // Skips unknown characters.
    static const char data[] = "\xffzab";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0xab));
    EXPECT_EQ(4, parser.GetPos());
  }
  {
    // Regular conversion.
    static const char data[] = "1A2b>abcd";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0x1a, 0x2b));
    EXPECT_EQ(5, parser.GetPos());
  }
  {
    // Position out of bounds.
    static const char data[] = "12ab>";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    parser.SetPos(5);
    EXPECT_THAT(parser.ReadHexString(), IsEmpty());

    parser.SetPos(6);
    EXPECT_THAT(parser.ReadHexString(), IsEmpty());

    parser.SetPos(std::numeric_limits<FX_FILESIZE>::max());
    EXPECT_THAT(parser.ReadHexString(), IsEmpty());

    // Check string still parses when set to 0.
    parser.SetPos(0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0x12, 0xab));
  }
  {
    // Missing ending >.
    static const char data[] = "1A2b";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0x1a, 0x2b));
    EXPECT_EQ(4, parser.GetPos());
  }
  {
    // Missing ending >.
    static const char data[] = "12abz";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0x12, 0xab));
    EXPECT_EQ(5, parser.GetPos());
  }
  {
    // Uneven number of bytes.
    static const char data[] = "1A2>asdf";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0x1a, 0x20));
    EXPECT_EQ(4, parser.GetPos());
  }
  {
    // Uneven number of bytes.
    static const char data[] = "1A2zasdf";
    CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
    EXPECT_THAT(parser.ReadHexString(), ElementsAre(0x1a, 0x2a, 0xdf));
    EXPECT_EQ(8, parser.GetPos());
  }
  {
    // Just ending character.
    const char gt = '>';
    CPDF_RustSyntaxParser parser(pdfium::byte_span_from_ref(gt), 0);
    EXPECT_THAT(parser.ReadHexString(), IsEmpty());
    EXPECT_EQ(1, parser.GetPos());
  }
}

TEST(RustSyntaxParserTest, PeekNextWord) {
  static const uint8_t data[] = "    WORD ";
  CPDF_RustSyntaxParser parser(data, 0);
  EXPECT_EQ("WORD", parser.PeekNextWord());
  EXPECT_EQ("WORD", parser.GetNextWord().word);
}

TEST(RustSyntaxParserTest, ReadStringLiteral) {
  static const char data[] = "hello \\n \\r \\t \\101 (nested) \\) world)";
  CPDF_RustSyntaxParser parser(ByteStringView(data).unsigned_span(), 0);
  EXPECT_EQ("hello \n \r \t A (nested) ) world", parser.ReadString());
}

TEST(RustSyntaxParserTest, FindTagAndSearch) {
  static const char data[] = "1 2 3 trailer << /Size 10 >> %EOF";
  auto span = ByteStringView(data).unsigned_span();
  CPDF_RustSyntaxParser rust_parser(span, 0);
  CPDF_SyntaxParser cpp_parser(
      pdfium::MakeRetain<CFX_ReadOnlySpanStream>(span));

  EXPECT_EQ(6, rust_parser.FindTag("trailer"));
  EXPECT_EQ(6, cpp_parser.FindTag("trailer"));

  rust_parser.SetPos(static_cast<FX_FILESIZE>(span.size() - 7));
  cpp_parser.SetPos(static_cast<FX_FILESIZE>(span.size() - 7));

  bool cpp_found = cpp_parser.BackwardsSearchToWord("trailer", 1024);
  bool rust_found = rust_parser.BackwardsSearchToWord("trailer", 1024);
  EXPECT_TRUE(cpp_found);
  EXPECT_TRUE(rust_found);
  EXPECT_EQ(cpp_parser.GetPos(), rust_parser.GetPos());
  EXPECT_EQ(6, rust_parser.GetPos());
}

TEST(RustSyntaxParserTest, DifferentialEquivalenceWithCppParser) {
  static const char test_stream[] =
      "%PDF-1.7\n"
      "12 0 obj\n"
      "<< /Type /Catalog /Pages 2 0 R >>\n"
      "endobj\n";
  auto span = ByteStringView(test_stream).unsigned_span();

  CPDF_RustSyntaxParser rust_parser(span, 0);
  CPDF_SyntaxParser cpp_parser(
      pdfium::MakeRetain<CFX_ReadOnlySpanStream>(span));

  uint32_t rust_obj = 0;
  uint32_t rust_gen = 0;
  EXPECT_TRUE(rust_parser.ParseIndirectObjectHeader(rust_obj, rust_gen));
  EXPECT_EQ(12u, rust_obj);
  EXPECT_EQ(0u, rust_gen);

  uint32_t cpp_obj = cpp_parser.GetDirectNum();
  uint32_t cpp_gen = cpp_parser.GetDirectNum();
  ByteString cpp_kw = cpp_parser.GetKeyword();
  EXPECT_EQ(12u, cpp_obj);
  EXPECT_EQ(0u, cpp_gen);
  EXPECT_EQ("obj", cpp_kw);

  EXPECT_EQ(rust_parser.GetKeyword(), cpp_parser.GetKeyword());
}
