// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfdoc/cpvt_section.h"

#include <memory>

#include "core/fpdfapi/font/cpdf_font.h"
#include "core/fpdfapi/page/cpdf_pagemodule.h"
#include "core/fpdfapi/parser/cpdf_test_document.h"
#include "core/fpdfdoc/cpvt_fontmap.h"
#include "core/fpdfdoc/cpvt_stub_provider.h"
#include "core/fpdfdoc/cpvt_variabletext.h"
#include "core/fxcrt/fx_codepage.h"
#include "core/fxcrt/retain_ptr.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {
constexpr uint16_t kHebrewAlef = 0x05D0;
constexpr uint16_t kHebrewBet = 0x05D1;
constexpr uint16_t kHebrewGimel = 0x05D2;
}

class CPVT_SectionTest : public testing::Test {
 public:
  void SetUp() override {
    pdfium::InitializePageModule();
    test_doc_ = std::make_unique<CPDF_TestDocument>();
    font_ = CPDF_Font::GetStockFont(test_doc_.get(), "Helvetica");
    font_map_ = std::make_unique<CPVT_FontMap>(test_doc_.get(), nullptr, font_,
                                               "Helvetica");
    provider_ = std::make_unique<CPVT_StubProvider>(font_map_.get());
  }

  void TearDown() override {
    provider_.reset();
    font_map_.reset();
    font_.Reset();
    test_doc_.reset();
    pdfium::DestroyPageModule();
  }

 protected:
  void PopulateSectionWithText(CPVT_Section& section,
                             const std::vector<uint32_t>& text) {
    section.SetPlace(CPVT_WordPlace(0, 0, -1));
    for (size_t i = 0; i < text.size(); ++i) {
      section.AddWord(
          CPVT_WordPlace(0, 0, i),
          CPVT_WordInfo(text[i], FX_Charset::kDefault, 0));
    }
  }

  void PopulateSectionWithMixedEnglishAndHebrew(CPVT_Section& section) {
    // "A B C " (3 English words + spaces) + "H1 H2" (Alef + space + Bet)
    PopulateSectionWithText(
        section,
        {'A', ' ', 'B', ' ', 'C', ' ', kHebrewAlef, ' ', kHebrewBet});
  }

  void PopulateSectionWithMixedHebrewAndEnglish(CPVT_Section& section) {
    // "H1 H2 H3 " (3 Hebrew words + spaces) + "A B" (2 English words)
    PopulateSectionWithText(
        section,
        {kHebrewAlef, ' ', kHebrewBet, ' ', kHebrewGimel, ' ', 'A', ' ', 'B'});
  }

  void AssertMixedEnglishAndHebrewLayout(
      const CPVT_Section& section,
      CPVT_VariableText::TextDirection dir) {
    ASSERT_EQ(9, section.GetWordArraySize());

    std::vector<int> expected_visual_order;
    if (dir == CPVT_VariableText::TextDirection::kAuto ||
        dir == CPVT_VariableText::TextDirection::kLeftToRight) {
      // EXPECTATION (CORRECT LTR LAYOUT):
      // `kAuto` now uses ICU UBA, which resolves to LTR because the first
      // strong character is English.
      // The RTL run [w4, sp4, w5] (indices 6, 7, 8) is macro-reversed.
      expected_visual_order = {0, 1, 2, 3, 4, 5, 8, 7, 6};
    } else {
      // EXPECTATION (CORRECT RTL LAYOUT):
      expected_visual_order = {8, 7, 6, 5, 0, 1, 2, 3, 4};
    }

    for (size_t i = 0; i < expected_visual_order.size() - 1; ++i) {
      EXPECT_LT(section.GetWordFromArray(expected_visual_order[i])->fWordX,
                section.GetWordFromArray(expected_visual_order[i + 1])->fWordX);
    }
  }

  void AssertMixedHebrewAndEnglishLayout(
      const CPVT_Section& section,
      CPVT_VariableText::TextDirection dir) {
    ASSERT_EQ(9, section.GetWordArraySize());

    std::vector<int> expected_visual_order;
    if (dir == CPVT_VariableText::TextDirection::kLeftToRight) {
      // EXPECTATION (CORRECT LTR LAYOUT):
      expected_visual_order = {4, 3, 2, 1, 0, 5, 6, 7, 8};
    } else if (dir == CPVT_VariableText::TextDirection::kAuto ||
               dir == CPVT_VariableText::TextDirection::kRightToLeft) {
      // EXPECTATION (CORRECT RTL LAYOUT):
      // `kAuto` now uses ICU UBA, which resolves to RTL because the first
      // strong character is Hebrew.
      expected_visual_order = {6, 7, 8, 5, 4, 3, 2, 1, 0};
    }

    for (size_t i = 0; i < expected_visual_order.size() - 1; ++i) {
      EXPECT_LT(section.GetWordFromArray(expected_visual_order[i])->fWordX,
                section.GetWordFromArray(expected_visual_order[i + 1])->fWordX);
    }
  }

  void InitializeVariableTextWithDefaults(CPVT_VariableText& vt) {
    vt.SetFontSize(10.0f);
    vt.SetPlateRect(CFX_FloatRect(0, 0, 1000, 1000));
  }

  void TestMixedTextLayout(CPVT_VariableText::TextDirection direction,
                           bool start_with_english) {
    CPVT_VariableText vt(provider_.get());
    InitializeVariableTextWithDefaults(vt);
    vt.SetTextDirection(direction);
    vt.Initialize();

    CPVT_Section section(&vt);
    if (start_with_english) {
      PopulateSectionWithMixedEnglishAndHebrew(section);
      section.Rearrange();
      AssertMixedEnglishAndHebrewLayout(section, direction);
    } else {
      PopulateSectionWithMixedHebrewAndEnglish(section);
      section.Rearrange();
      AssertMixedHebrewAndEnglishLayout(section, direction);
    }
  }
  void PopulateSectionWithHello(CPVT_Section& section) {
    section.SetPlace(CPVT_WordPlace(0, 0, -1));

    section.AddWord(CPVT_WordPlace(0, 0, 0),
                    CPVT_WordInfo('h', FX_Charset::kDefault, 0));
    section.AddWord(CPVT_WordPlace(0, 0, 1),
                    CPVT_WordInfo('e', FX_Charset::kDefault, 0));
    section.AddWord(CPVT_WordPlace(0, 0, 2),
                    CPVT_WordInfo('l', FX_Charset::kDefault, 0));
    section.AddWord(CPVT_WordPlace(0, 0, 3),
                    CPVT_WordInfo('l', FX_Charset::kDefault, 0));
    section.AddWord(CPVT_WordPlace(0, 0, 4),
                    CPVT_WordInfo('o', FX_Charset::kDefault, 0));

    CPVT_LineInfo lineinfo;
    lineinfo.nBeginWordIndex = 0;
    lineinfo.nEndWordIndex = 4;
    section.AddLine(lineinfo);
    section.ResetLinePlace();
  }

  std::unique_ptr<CPDF_TestDocument> test_doc_;
  RetainPtr<CPDF_Font> font_;
  std::unique_ptr<CPVT_FontMap> font_map_;
  std::unique_ptr<CPVT_StubProvider> provider_;
};

TEST_F(CPVT_SectionTest, ClearLeftWords) {
  CPVT_VariableText vt(provider_.get());
  vt.Initialize();
  CPVT_Section section(&vt);
  PopulateSectionWithHello(section);

  // Clear "hel" [0, 2] by passing in a placeholder for the previous section.
  section.ClearWords(
      CPVT_WordRange(CPVT_WordPlace(-1, 0, -1), CPVT_WordPlace(0, 0, 2)));

  ASSERT_EQ(2, section.GetWordArraySize());
  const CPVT_WordInfo* word0 = section.GetWordFromArray(0);
  ASSERT_TRUE(word0);
  EXPECT_EQ('l', word0->Word);
  const CPVT_WordInfo* word1 = section.GetWordFromArray(1);
  ASSERT_TRUE(word1);
  EXPECT_EQ('o', word1->Word);
}

TEST_F(CPVT_SectionTest, ClearRightWords) {
  CPVT_VariableText vt(provider_.get());
  vt.Initialize();
  CPVT_Section section(&vt);
  PopulateSectionWithHello(section);

  // Clear "llo" [2, 4] by passing in a placeholder for the next section.
  section.ClearWords(
      CPVT_WordRange(CPVT_WordPlace(0, 0, 1), CPVT_WordPlace(1, 0, -1)));

  ASSERT_EQ(2, section.GetWordArraySize());
  const CPVT_WordInfo* word0 = section.GetWordFromArray(0);
  ASSERT_TRUE(word0);
  EXPECT_EQ('h', word0->Word);
  const CPVT_WordInfo* word1 = section.GetWordFromArray(1);
  ASSERT_TRUE(word1);
  EXPECT_EQ('e', word1->Word);
}

TEST_F(CPVT_SectionTest, ClearMidWords) {
  CPVT_VariableText vt(provider_.get());
  vt.Initialize();
  CPVT_Section section(&vt);
  PopulateSectionWithHello(section);

  // Clear "ell" [1, 3] by passing in the word range (0, 3].
  section.ClearWords(
      CPVT_WordRange(CPVT_WordPlace(0, 0, 0), CPVT_WordPlace(0, 0, 3)));

  ASSERT_EQ(2, section.GetWordArraySize());
  const CPVT_WordInfo* word0 = section.GetWordFromArray(0);
  ASSERT_TRUE(word0);
  EXPECT_EQ('h', word0->Word);
  const CPVT_WordInfo* word1 = section.GetWordFromArray(1);
  ASSERT_TRUE(word1);
  EXPECT_EQ('o', word1->Word);
}

TEST_F(CPVT_SectionTest, ClearAllWords) {
  CPVT_VariableText vt(provider_.get());
  vt.Initialize();
  CPVT_Section section(&vt);
  PopulateSectionWithHello(section);

  // Clear all words by passing in placeholders for the previous and next
  // sections.
  section.ClearWords(
      CPVT_WordRange(CPVT_WordPlace(-1, 0, -1), CPVT_WordPlace(1, 0, -1)));

  EXPECT_EQ(0, section.GetWordArraySize());
}

TEST_F(CPVT_SectionTest, OutputLines_MixedEnglishAndHebrew_AutoDirection) {
  TestMixedTextLayout(CPVT_VariableText::TextDirection::kAuto, true);
}

TEST_F(CPVT_SectionTest,
       OutputLines_MixedEnglishAndHebrew_ExplicitLeftToRight) {
  TestMixedTextLayout(CPVT_VariableText::TextDirection::kLeftToRight, true);
}

TEST_F(CPVT_SectionTest,
       OutputLines_MixedEnglishAndHebrew_ExplicitRightToLeft) {
  TestMixedTextLayout(CPVT_VariableText::TextDirection::kRightToLeft, true);
}

TEST_F(CPVT_SectionTest, OutputLines_MixedHebrewAndEnglish_AutoDirection) {
  TestMixedTextLayout(CPVT_VariableText::TextDirection::kAuto, false);
}

TEST_F(CPVT_SectionTest,
       OutputLines_MixedHebrewAndEnglish_ExplicitLeftToRight) {
  TestMixedTextLayout(CPVT_VariableText::TextDirection::kLeftToRight, false);
}

TEST_F(CPVT_SectionTest,
       OutputLines_MixedHebrewAndEnglish_ExplicitRightToLeft) {
  TestMixedTextLayout(CPVT_VariableText::TextDirection::kRightToLeft, false);
}

TEST_F(CPVT_SectionTest, OutputLines_Multiline_MixedEnglishAndHebrew) {
  CPVT_VariableText vt(provider_.get());
  vt.SetFontSize(10.0f);
  // Narrow width to force word wrap (stub font chars are 0.1 wide)
  vt.SetPlateRect(CFX_FloatRect(0, 0, 0.45f, 1000));
  vt.SetAutoReturn(true);
  vt.Initialize();

  CPVT_Section section(&vt);
  PopulateSectionWithMixedEnglishAndHebrew(section);
  section.Rearrange();

  // EXPECTATION (CORRECT ICU UBA LAYOUT):
  // With `SetAutoReturn(true)` and a constrained plate width, the text wraps
  // into 3 lines:
  // Line 1: "A B "
  // Line 2: "C H1 "
  // Line 3: "H2"
  // The ICU UBA layout resolves the paragraph direction to LTR (based on the
  // first strong character 'A').
  // When resolving visual runs for physical line 2, the UBA algorithm maintains
  // the paragraph's overall LTR context. The spaces are resolved as LTR, and
  // the X coordinates correctly progress LTR (X increases).

  std::vector<int> line1_order = {0, 1, 2, 3};
  for (size_t i = 0; i < line1_order.size() - 1; ++i) {
    EXPECT_LT(section.GetWordFromArray(line1_order[i])->fWordX,
              section.GetWordFromArray(line1_order[i + 1])->fWordX);
  }

  // Line 2: Correctly resolved as LTR using paragraph context
  std::vector<int> line2_order = {4, 5, 6, 7};
  for (size_t i = 0; i < line2_order.size() - 1; ++i) {
    EXPECT_LT(section.GetWordFromArray(line2_order[i])->fWordX,
              section.GetWordFromArray(line2_order[i + 1])->fWordX);
  }
}
