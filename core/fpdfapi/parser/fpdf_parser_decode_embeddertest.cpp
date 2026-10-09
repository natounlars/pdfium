// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/fpdf_parser_decode.h"

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "build/build_config.h"
#include "public/cpp/fpdf_scopers.h"
#include "testing/embedder_test.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/test_support.h"

using testing::ElementsAre;
using testing::HasSubstr;
using testing::Not;

namespace {

std::optional<uint32_t> ParseHex4(std::string_view hex) {
  if (hex.size() < 4) {
    return std::nullopt;
  }
  uint32_t val = 0;
  for (size_t i = 0; i < 4; ++i) {
    char c = hex[i];
    if (c >= '0' && c <= '9') {
      val <<= 4;
      val |= (c - '0');
    } else if (c >= 'A' && c <= 'F') {
      val <<= 4;
      val |= (c - 'A' + 10);
    } else if (c >= 'a' && c <= 'f') {
      val <<= 4;
      val |= (c - 'a' + 10);
    } else {
      return std::nullopt;
    }
  }
  return val;
}

void AppendUtf8(uint32_t codepoint, std::string* out) {
  if (codepoint <= 0x7F) {
    out->push_back(static_cast<char>(codepoint));
  } else if (codepoint <= 0x7FF) {
    out->push_back(static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F)));
    out->push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
  } else if (codepoint <= 0xFFFF) {
    out->push_back(static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F)));
    out->push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
    out->push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
  } else if (codepoint <= 0x10FFFF) {
    out->push_back(static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07)));
    out->push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
    out->push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
    out->push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
  }
}

std::vector<std::string> ExtractTextLinesFromDisplayList(
    const std::string& display_list) {
  std::vector<std::string> lines;
  size_t pos = 0;
  while ((pos = display_list.find("DrawDeviceText", pos)) !=
         std::string::npos) {
    size_t line_end = display_list.find('\n', pos);
    if (line_end == std::string::npos) {
      line_end = display_list.size();
    }
    std::string_view line(&display_list[pos], line_end - pos);
    std::string text;
    size_t u_pos = 0;
    while ((u_pos = line.find("u=U+", u_pos)) != std::string_view::npos) {
      u_pos += 4;
      if (u_pos + 4 <= line.size()) {
        std::optional<uint32_t> codepoint = ParseHex4(line.substr(u_pos, 4));
        if (codepoint.has_value() && codepoint.value() > 0) {
          AppendUtf8(codepoint.value(), &text);
        }
        u_pos += 4;
      }
    }
    if (!text.empty()) {
      lines.push_back(std::move(text));
    }
    pos = line_end;
  }
  return lines;
}

}  // namespace

using FPDFParserDecodeEmbedderTest = EmbedderTest;

TEST_F(FPDFParserDecodeEmbedderTest, Bug552046) {
  // Tests specifying multiple image filters for a stream. Should not cause a
  // crash when rendered and should produce a blank page.
  ASSERT_TRUE(OpenDocument("bug_552046.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  std::string dl = RenderLoadedPageToDisplayList(page.get());
  EXPECT_THAT(dl, Not(HasSubstr("DrawDeviceText")));
  EXPECT_THAT(dl, Not(HasSubstr("DrawPath")));
  EXPECT_THAT(dl, Not(HasSubstr("StartDIBits")));
}

TEST_F(FPDFParserDecodeEmbedderTest, Bug555784) {
  // Tests bad input to the run length decoder that caused a heap overflow.
  // Should not cause a crash when rendered. The image is 81915 pixels wide
  // with 3277 DeviceN components at 16 bits each, which is a valid but
  // enormous pitch, so its one scanline does get decoded and drawn.
  ASSERT_TRUE(OpenDocument("bug_555784.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  std::string dl = RenderLoadedPageToDisplayList(page.get());
  EXPECT_THAT(dl, HasSubstr("StartDIBits size=[81915,1] bpp=24"));
}

TEST_F(FPDFParserDecodeEmbedderTest, Bug455199) {
  // Tests object numbers with a value > 01000000.
  // Should open successfully.
  ASSERT_TRUE(OpenDocument("bug_455199.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  std::string dl = RenderLoadedPageToDisplayList(page.get());
  EXPECT_THAT(ExtractTextLinesFromDisplayList(dl),
              ElementsAre("Hello, world!", "Goodbye, world!"));
}
