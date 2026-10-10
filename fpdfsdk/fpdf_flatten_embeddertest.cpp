// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "build/build_config.h"
#include "core/fxge/cfx_renderdevice.h"
#include "public/fpdf_flatten.h"
#include "public/fpdfview.h"
#include "testing/embedder_test.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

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

class FPDFFlattenEmbedderTest : public EmbedderTest {};

}  // namespace

TEST_F(FPDFFlattenEmbedderTest, FlatNothing) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedPage page = LoadScopedPage(0);
  EXPECT_TRUE(page);
  EXPECT_EQ(FLATTEN_NOTHINGTODO,
            FPDFPage_Flatten(page.get(), FLAT_NORMALDISPLAY));
}

#if defined(PDF_ENABLE_XFA)
TEST_F(FPDFFlattenEmbedderTest, RejectsFullXfaPageWithoutPdfBacking) {
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));
  ASSERT_EQ(FORMTYPE_XFA_FULL, FPDF_GetFormType(document()));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  FS_RECTF bounds;
  ASSERT_FALSE(FPDF_GetPageBoundingBox(page.get(), &bounds));
  EXPECT_EQ(FLATTEN_FAIL, FPDFPage_Flatten(page.get(), FLAT_NORMALDISPLAY));
}
#endif  // defined(PDF_ENABLE_XFA)

TEST_F(FPDFFlattenEmbedderTest, FlatNormal) {
  ASSERT_TRUE(OpenDocument("annotiter.pdf"));
  ScopedPage page = LoadScopedPage(0);
  EXPECT_TRUE(page);
  EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_NORMALDISPLAY));
}

TEST_F(FPDFFlattenEmbedderTest, FlatPrint) {
  ASSERT_TRUE(OpenDocument("annotiter.pdf"));
  ScopedPage page = LoadScopedPage(0);
  EXPECT_TRUE(page);
  EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_PRINT));
}

TEST_F(FPDFFlattenEmbedderTest, FlatWithBadFont) {
  ASSERT_TRUE(OpenDocument("344775293.pdf"));
  ScopedPage page = LoadScopedPage(0);
  EXPECT_TRUE(page);

  FORM_OnLButtonDown(form_handle(), page.get(), 0, 20, 30);
  FORM_OnLButtonUp(form_handle(), page.get(), 0, 20, 30);

  EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_PRINT));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

  EXPECT_THAT(GetString(), Not(HasSubstr("/PDFDocEncoding")));
}

TEST_F(FPDFFlattenEmbedderTest, FlatWithFontNoBaseEncoding) {
  ASSERT_TRUE(OpenDocument("363015187.pdf"));
  ScopedPage page = LoadScopedPage(0);
  EXPECT_TRUE(page);

  EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_PRINT));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

  EXPECT_THAT(GetString(), HasSubstr("/Differences"));
}

TEST_F(FPDFFlattenEmbedderTest, Bug861842) {
  ASSERT_TRUE(OpenDocument("bug_861842.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  EXPECT_THAT(RenderLoadedPageWithFlagsToDisplayList(page.get(), FPDF_ANNOT),
              HasSubstr("u=U+2714"));

  EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_PRINT));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

  // Flattening this page incorrectly produces a blank page (crbug.com/861842).
  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);
  std::string saved_dl =
      RenderSavedPageWithFlagsToDisplayList(saved_page.get(), FPDF_ANNOT);
  EXPECT_THAT(saved_dl, Not(HasSubstr("DrawDeviceText")));
  EXPECT_THAT(saved_dl, Not(HasSubstr("DrawPath")));
}

TEST_F(FPDFFlattenEmbedderTest, Bug889099) {
  ASSERT_TRUE(OpenDocument("bug_889099.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  // The original document has a malformed media box; the height is -400.
  EXPECT_THAT(
      ExtractTextLinesFromDisplayList(
          RenderLoadedPageWithFlagsToDisplayList(page.get(), FPDF_ANNOT)),
      ElementsAre("Good :]"));

  EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_PRINT));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);
  EXPECT_THAT(
      ExtractTextLinesFromDisplayList(
          RenderSavedPageWithFlagsToDisplayList(saved_page.get(), FPDF_ANNOT)),
      ElementsAre("Good :]"));
}

TEST_F(FPDFFlattenEmbedderTest, Bug890322) {
  ASSERT_TRUE(OpenDocument("bug_890322.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  static constexpr char kBluePath[] =
      "DrawPath fill=0xff0000ff stroke=0xff000000";
  EXPECT_THAT(RenderLoadedPageWithFlagsToDisplayList(page.get(), FPDF_ANNOT),
              HasSubstr(kBluePath));

  EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_PRINT));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);
  EXPECT_THAT(
      RenderSavedPageWithFlagsToDisplayList(saved_page.get(), FPDF_ANNOT),
      HasSubstr(kBluePath));
}

TEST_F(FPDFFlattenEmbedderTest, Bug896366) {
  ASSERT_TRUE(OpenDocument("bug_896366.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  static constexpr char kBluePath[] =
      "DrawPath fill=0xff0000ff stroke=0xff000000";
  EXPECT_THAT(RenderLoadedPageWithFlagsToDisplayList(page.get(), FPDF_ANNOT),
              HasSubstr(kBluePath));

  EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_PRINT));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);
  EXPECT_THAT(
      RenderSavedPageWithFlagsToDisplayList(saved_page.get(), FPDF_ANNOT),
      HasSubstr(kBluePath));
}

TEST_F(FPDFFlattenEmbedderTest, FlattenShouldRemoveAcroForm) {
  ASSERT_TRUE(OpenDocument("text_form.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  EXPECT_EQ(FPDFPage_Flatten(page.get(), FLAT_NORMALDISPLAY), FLATTEN_SUCCESS);

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  EXPECT_EQ(FORMTYPE_NONE, FPDF_GetFormType(saved_doc.get()));
}

TEST_F(FPDFFlattenEmbedderTest, FlattenSharedAnnotArrayKeepsAcroForm) {
  ASSERT_TRUE(OpenDocument("bug_498010830_shared_annots.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  EXPECT_EQ(FPDFPage_Flatten(page.get(), FLAT_NORMALDISPLAY), FLATTEN_SUCCESS);

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  {
    ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
    ASSERT_TRUE(saved_doc);
    EXPECT_EQ(FORMTYPE_ACRO_FORM, FPDF_GetFormType(saved_doc.get()));
  }
  ClearString();

  ScopedPage page1 = LoadScopedPage(1);
  ASSERT_TRUE(page1);
  EXPECT_EQ(FPDFPage_Flatten(page1.get(), FLAT_NORMALDISPLAY), FLATTEN_SUCCESS);

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  EXPECT_EQ(FORMTYPE_NONE, FPDF_GetFormType(saved_doc.get()));
}

TEST_F(FPDFFlattenEmbedderTest, FlattenSharedWidgetAnnotKeepsAcroForm) {
  ASSERT_TRUE(OpenDocument("bug_498010830_shared_widget.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  EXPECT_EQ(FPDFPage_Flatten(page.get(), FLAT_NORMALDISPLAY), FLATTEN_SUCCESS);

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  {
    ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
    ASSERT_TRUE(saved_doc);
    EXPECT_EQ(FORMTYPE_ACRO_FORM, FPDF_GetFormType(saved_doc.get()));
  }
  ClearString();

  ScopedPage page1 = LoadScopedPage(1);
  ASSERT_TRUE(page1);
  EXPECT_EQ(FPDFPage_Flatten(page1.get(), FLAT_NORMALDISPLAY), FLATTEN_SUCCESS);

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  EXPECT_EQ(FORMTYPE_NONE, FPDF_GetFormType(saved_doc.get()));
}
