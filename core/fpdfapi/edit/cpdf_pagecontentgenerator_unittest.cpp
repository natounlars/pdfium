// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/edit/cpdf_pagecontentgenerator.h"

#include <iterator>
#include <memory>
#include <utility>

#include "core/fpdfapi/font/cpdf_font.h"
#include "core/fpdfapi/page/cpdf_colorspace.h"
#include "core/fpdfapi/page/cpdf_docpagedata.h"
#include "core/fpdfapi/page/cpdf_form.h"
#include "core/fpdfapi/page/cpdf_page.h"
#include "core/fpdfapi/page/cpdf_pathobject.h"
#include "core/fpdfapi/page/cpdf_textobject.h"
#include "core/fpdfapi/page/cpdf_textstate.h"
#include "core/fpdfapi/page/test_with_page_module.h"
#include "core/fpdfapi/parser/cpdf_array.h"
#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_document.h"
#include "core/fpdfapi/parser/cpdf_name.h"
#include "core/fpdfapi/parser/cpdf_parser.h"
#include "core/fpdfapi/parser/cpdf_reference.h"
#include "core/fpdfapi/parser/cpdf_stream.h"
#include "core/fpdfapi/parser/cpdf_stream_acc.h"
#include "core/fpdfapi/parser/cpdf_test_document.h"
#include "core/fxcrt/data_vector.h"
#include "core/fxge/cfx_fillrenderoptions.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

ByteString GetStreamData(RetainPtr<const CPDF_Stream> stream) {
  auto acc = pdfium::MakeRetain<CPDF_StreamAcc>(std::move(stream));
  acc->LoadAllDataFiltered();
  return ByteString(ByteStringView(acc->GetSpan()));
}

RetainPtr<CPDF_Dictionary> CreateType1FontDict(CPDF_Document* doc,
                                               ByteStringView base_font) {
  auto font_dict = doc->NewIndirect<CPDF_Dictionary>();
  font_dict->SetNewFor<CPDF_Name>("Type", "Font");
  font_dict->SetNewFor<CPDF_Name>("Subtype", "Type1");
  font_dict->SetNewFor<CPDF_Name>("BaseFont", ByteString(base_font));
  return font_dict;
}

}  // namespace

class CPDFPageContentGeneratorTest : public TestWithPageModule {
 protected:
  void TestProcessPath(CPDF_PageContentGenerator* pGen,
                       fxcrt::ostringstream* buf,
                       CPDF_PathObject* pPathObj) {
    pGen->ProcessPath(buf, pPathObj);
  }

  RetainPtr<const CPDF_Dictionary> TestGetResource(
      CPDF_PageContentGenerator* pGen,
      ByteStringView type,
      ByteStringView name) {
    RetainPtr<const CPDF_Dictionary> pResources =
        pGen->obj_holder_->GetResources();
    return pResources->GetDictFor(type)->GetDictFor(name);
  }

  void TestProcessText(CPDF_PageContentGenerator* pGen,
                       fxcrt::ostringstream* buf,
                       CPDF_TextObject* pTextObj) {
    pGen->ProcessText(buf, pTextObj);
  }
};

TEST_F(CPDFPageContentGeneratorTest, ProcessRect) {
  auto pPathObj = std::make_unique<CPDF_PathObject>();
  pPathObj->set_stroke(true);
  pPathObj->set_filltype(CFX_FillRenderOptions::FillType::kEvenOdd);
  pPathObj->path().AppendRect(10, 5, 13, 30);

  auto dummy_page_dict = pdfium::MakeRetain<CPDF_Dictionary>();
  auto pTestPage = pdfium::MakeRetain<CPDF_Page>(nullptr, dummy_page_dict);
  CPDF_PageContentGenerator generator(pTestPage.Get());
  fxcrt::ostringstream buf;
  TestProcessPath(&generator, &buf, pPathObj.get());
  EXPECT_EQ("q 10 5 3 25 re B* Q\n", ByteString(buf));

  pPathObj = std::make_unique<CPDF_PathObject>();
  pPathObj->path().AppendPoint(CFX_PointF(0, 0), CFX_Path::Point::Type::kMove);
  pPathObj->path().AppendPoint(CFX_PointF(5.2f, 0),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(5.2f, 3.78f),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPointAndClose(CFX_PointF(0, 3.78f),
                                       CFX_Path::Point::Type::kLine);
  buf.str("");
  TestProcessPath(&generator, &buf, pPathObj.get());
  EXPECT_EQ("q 0 0 5.2 3.78 re n Q\n", ByteString(buf));

  // A rectangle with a duplicate second point, so its third point is not the
  // opposite corner.
  pPathObj = std::make_unique<CPDF_PathObject>();
  pPathObj->path().AppendPoint(CFX_PointF(0, 0), CFX_Path::Point::Type::kMove);
  pPathObj->path().AppendPoint(CFX_PointF(0, 0), CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(2, 0), CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(2, 1), CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(0, 1), CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(0, 0), CFX_Path::Point::Type::kLine);
  buf.str("");
  TestProcessPath(&generator, &buf, pPathObj.get());
  EXPECT_EQ("q 0 0 2 1 re n Q\n", ByteString(buf));

  // A rectangle with an extra point in the middle of its first edge, so its
  // third point is not the opposite corner either.
  pPathObj = std::make_unique<CPDF_PathObject>();
  pPathObj->path().AppendPoint(CFX_PointF(0, 0), CFX_Path::Point::Type::kMove);
  pPathObj->path().AppendPoint(CFX_PointF(50, 0), CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(100, 0),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(100, 100),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(0, 100),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPointAndClose(CFX_PointF(0, 0),
                                       CFX_Path::Point::Type::kLine);
  buf.str("");
  TestProcessPath(&generator, &buf, pPathObj.get());
  EXPECT_EQ("q 0 0 100 100 re n Q\n", ByteString(buf));

  // Same as above, but closed without repeating the first point.
  pPathObj = std::make_unique<CPDF_PathObject>();
  pPathObj->path().AppendPoint(CFX_PointF(0, 0), CFX_Path::Point::Type::kMove);
  pPathObj->path().AppendPoint(CFX_PointF(50, 0), CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(100, 0),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(100, 100),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPointAndClose(CFX_PointF(0, 100),
                                       CFX_Path::Point::Type::kLine);
  buf.str("");
  TestProcessPath(&generator, &buf, pPathObj.get());
  EXPECT_EQ("q 0 0 100 100 re n Q\n", ByteString(buf));
}

TEST_F(CPDFPageContentGeneratorTest, Bug937) {
  static const std::vector<float> rgb = {0.000000000000000000001f, 0.7f, 0.35f};
  RetainPtr<CPDF_ColorSpace> pCS =
      CPDF_ColorSpace::GetStockCS(CPDF_ColorSpace::Family::kDeviceRGB);
  {
    auto pPathObj = std::make_unique<CPDF_PathObject>();
    pPathObj->set_filltype(CFX_FillRenderOptions::FillType::kWinding);

    // Test code in ProcessPath that generates re operator
    pPathObj->path().AppendRect(0.000000000000000000001,
                                0.000000000000000000001, 100, 100);

    pPathObj->mutable_color_state().SetFillColor(pCS, rgb);
    pPathObj->mutable_color_state().SetStrokeColor(pCS, rgb);
    pPathObj->mutable_graph_state().SetLineWidth(200000000000000000001.0);
    pPathObj->Transform(CFX_Matrix(1, 0, 0, 1, 0.000000000000000000001,
                                   200000000000000.000002));

    auto dummy_page_dict = pdfium::MakeRetain<CPDF_Dictionary>();
    auto pTestPage = pdfium::MakeRetain<CPDF_Page>(nullptr, dummy_page_dict);
    CPDF_PageContentGenerator generator(pTestPage.Get());
    fxcrt::ostringstream buf;
    TestProcessPath(&generator, &buf, pPathObj.get());
    EXPECT_EQ(
        "q .000000000000000000001 .7 .35 rg "
        ".000000000000000000001 .7 .35 RG "
        "200000000000000000000 w 1 0 0 1 .000000000000000000001 "
        "200000000000000 cm .000000000000000000001 "
        ".000000000000000000001 100 100 re f Q\n",
        ByteString(buf));
  }

  {
    // Test code in ProcessPath that handles bezier operator
    auto pPathObj = std::make_unique<CPDF_PathObject>();
    pPathObj->mutable_color_state().SetFillColor(pCS, rgb);
    pPathObj->mutable_color_state().SetStrokeColor(pCS, rgb);
    pPathObj->mutable_graph_state().SetLineWidth(2.000000000000000000001);
    pPathObj->Transform(CFX_Matrix(1, 0, 0, 1, 432, 500000000000000.000002));

    pPathObj->set_filltype(CFX_FillRenderOptions::FillType::kWinding);
    pPathObj->path().AppendPoint(CFX_PointF(0.000000000000000000001f, 4.67f),
                                 CFX_Path::Point::Type::kMove);
    pPathObj->path().AppendPoint(
        CFX_PointF(0.000000000000000000001, 100000000000000.000002),
        CFX_Path::Point::Type::kLine);
    pPathObj->path().AppendPoint(CFX_PointF(0.0000000000001f, 3.15f),
                                 CFX_Path::Point::Type::kBezier);
    pPathObj->path().AppendPoint(CFX_PointF(3.57f, 2.98f),
                                 CFX_Path::Point::Type::kBezier);
    pPathObj->path().AppendPointAndClose(
        CFX_PointF(53.4f, 5000000000000000000.00000000000000004),
        CFX_Path::Point::Type::kBezier);
    auto dummy_page_dict = pdfium::MakeRetain<CPDF_Dictionary>();
    auto pTestPage = pdfium::MakeRetain<CPDF_Page>(nullptr, dummy_page_dict);
    CPDF_PageContentGenerator generator(pTestPage.Get());
    fxcrt::ostringstream buf;

    TestProcessPath(&generator, &buf, pPathObj.get());
    EXPECT_EQ(
        "q .000000000000000000001 .7 .35 rg "
        ".000000000000000000001 .7 .35 RG 2 w 1 0 0 1 432 "
        "500000000000000 cm .000000000000000000001 4.67 m "
        ".000000000000000000001 100000000000000 l "
        ".0000000000001 3.15 3.57 2.98 53.4 "
        "5000000000000000000 c h f Q\n",
        ByteString(buf));
  }
}

TEST_F(CPDFPageContentGeneratorTest, ProcessPath) {
  auto pPathObj = std::make_unique<CPDF_PathObject>();
  pPathObj->set_filltype(CFX_FillRenderOptions::FillType::kWinding);
  pPathObj->path().AppendPoint(CFX_PointF(3.102f, 4.67f),
                               CFX_Path::Point::Type::kMove);
  pPathObj->path().AppendPoint(CFX_PointF(5.45f, 0.29f),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(4.24f, 3.15f),
                               CFX_Path::Point::Type::kBezier);
  pPathObj->path().AppendPoint(CFX_PointF(4.65f, 2.98f),
                               CFX_Path::Point::Type::kBezier);
  pPathObj->path().AppendPoint(CFX_PointF(3.456f, 0.24f),
                               CFX_Path::Point::Type::kBezier);
  pPathObj->path().AppendPoint(CFX_PointF(10.6f, 11.15f),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(11, 12.5f),
                               CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPoint(CFX_PointF(11.46f, 12.67f),
                               CFX_Path::Point::Type::kBezier);
  pPathObj->path().AppendPoint(CFX_PointF(11.84f, 12.96f),
                               CFX_Path::Point::Type::kBezier);
  pPathObj->path().AppendPointAndClose(CFX_PointF(12, 13.64f),
                                       CFX_Path::Point::Type::kBezier);

  auto dummy_page_dict = pdfium::MakeRetain<CPDF_Dictionary>();
  auto pTestPage = pdfium::MakeRetain<CPDF_Page>(nullptr, dummy_page_dict);
  CPDF_PageContentGenerator generator(pTestPage.Get());
  fxcrt::ostringstream buf;
  TestProcessPath(&generator, &buf, pPathObj.get());
  EXPECT_EQ(
      "q 3.102 4.67 m 5.45 .29 l 4.24 "
      "3.15 4.65 2.98 3.456 .24 c 10.6 "
      "11.15 l 11 12.5 l 11.46 12.67 11.84 12.96 12 13.64 c h f"
      " Q\n",
      ByteString(buf));
}

TEST_F(CPDFPageContentGeneratorTest, ProcessGraphics) {
  auto pPathObj = std::make_unique<CPDF_PathObject>();
  pPathObj->set_stroke(true);
  pPathObj->set_filltype(CFX_FillRenderOptions::FillType::kWinding);
  pPathObj->path().AppendPoint(CFX_PointF(1, 2), CFX_Path::Point::Type::kMove);
  pPathObj->path().AppendPoint(CFX_PointF(3, 4), CFX_Path::Point::Type::kLine);
  pPathObj->path().AppendPointAndClose(CFX_PointF(5, 6),
                                       CFX_Path::Point::Type::kLine);

  static const std::vector<float> rgb = {0.5f, 0.7f, 0.35f};
  RetainPtr<CPDF_ColorSpace> pCS =
      CPDF_ColorSpace::GetStockCS(CPDF_ColorSpace::Family::kDeviceRGB);
  pPathObj->mutable_color_state().SetFillColor(pCS, rgb);

  static const std::vector<float> rgb2 = {1, 0.9f, 0};
  pPathObj->mutable_color_state().SetStrokeColor(pCS, rgb2);
  pPathObj->mutable_general_state().SetFillAlpha(0.5f);
  pPathObj->mutable_general_state().SetStrokeAlpha(0.8f);

  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> pPageDict(doc->CreateNewPage(0));
  auto pTestPage = pdfium::MakeRetain<CPDF_Page>(doc.get(), pPageDict);
  CPDF_PageContentGenerator generator(pTestPage.Get());
  fxcrt::ostringstream buf;
  TestProcessPath(&generator, &buf, pPathObj.get());
  ByteString path_string(buf);

  // Color RGB values used are integers divided by 255.
  const ByteStringView kExpectedStringStart = "q .5 .7 .35 rg 1 .9 0 RG /";
  const ByteStringView kExpectedStringEnd = " gs 1 2 m 3 4 l 5 6 l h B Q\n";
  const size_t kExpectedStringMinLength =
      kExpectedStringStart.GetLength() + kExpectedStringEnd.GetLength();
  EXPECT_EQ(kExpectedStringStart,
            path_string.First(kExpectedStringStart.GetLength()));
  EXPECT_EQ(kExpectedStringEnd,
            path_string.Last(kExpectedStringEnd.GetLength()));
  ASSERT_GT(path_string.GetLength(), kExpectedStringMinLength);
  RetainPtr<const CPDF_Dictionary> external_gs =
      TestGetResource(&generator, "ExtGState",
                      path_string.AsStringView().Substr(
                          kExpectedStringStart.GetLength(),
                          path_string.GetLength() - kExpectedStringMinLength));
  ASSERT_TRUE(external_gs);
  EXPECT_EQ(0.5f, external_gs->GetFloatFor("ca"));
  EXPECT_EQ(0.8f, external_gs->GetFloatFor("CA"));

  // Same path, now with a stroke.
  pPathObj->mutable_graph_state().SetLineWidth(10.5f);
  buf.str("");
  TestProcessPath(&generator, &buf, pPathObj.get());
  const ByteStringView kExpectedStringStart2 =
      "q .5 .7 .35 rg 1 .9 0 RG 10.5 w /";
  ByteString path_string2(buf);
  EXPECT_EQ(kExpectedStringStart2,
            path_string2.First(kExpectedStringStart2.GetLength()));
  EXPECT_EQ(kExpectedStringEnd,
            path_string2.Last(kExpectedStringEnd.GetLength()));

  // Compare with the previous (should use same dictionary for gs)
  const size_t kExpectedStringsLengthDifference =
      kExpectedStringStart2.GetLength() - kExpectedStringStart.GetLength();
  EXPECT_EQ(path_string.GetLength() + kExpectedStringsLengthDifference,
            path_string2.GetLength());
  EXPECT_EQ(
      path_string.Substr(kExpectedStringStart.GetLength(),
                         path_string.GetLength() - kExpectedStringMinLength),
      path_string2.Substr(kExpectedStringStart2.GetLength(),
                          path_string2.GetLength() - kExpectedStringMinLength -
                              kExpectedStringsLengthDifference));
}

TEST_F(CPDFPageContentGeneratorTest, ProcessStandardText) {
  // Checking font whose font dictionary is not yet indirect object.
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> pPageDict(doc->CreateNewPage(0));
  auto pTestPage = pdfium::MakeRetain<CPDF_Page>(doc.get(), pPageDict);
  CPDF_PageContentGenerator generator(pTestPage.Get());
  auto pTextObj = std::make_unique<CPDF_TextObject>();
  pTextObj->mutable_text_state().SetFont(
      CPDF_Font::GetStockFont(doc.get(), "Times-Roman"));
  pTextObj->mutable_text_state().SetFontSize(10.0f);

  static const std::vector<float> rgb = {0.5f, 0.7f, 0.35f};
  RetainPtr<CPDF_ColorSpace> pCS =
      CPDF_ColorSpace::GetStockCS(CPDF_ColorSpace::Family::kDeviceRGB);
  pTextObj->mutable_color_state().SetFillColor(pCS, rgb);

  static const std::vector<float> rgb2 = {1, 0.9f, 0};
  pTextObj->mutable_color_state().SetStrokeColor(pCS, rgb2);
  pTextObj->mutable_general_state().SetFillAlpha(0.5f);
  pTextObj->mutable_general_state().SetStrokeAlpha(0.8f);
  pTextObj->Transform(CFX_Matrix(1, 0, 0, 1, 100, 100));
  pTextObj->SetText("Hello World");
  fxcrt::ostringstream buf;
  TestProcessText(&generator, &buf, pTextObj.get());
  ByteString text_string(buf);
  auto first_resource_at = text_string.Find('/');
  ASSERT_TRUE(first_resource_at.has_value());
  first_resource_at = first_resource_at.value() + 1;
  auto second_resource_at = text_string.ReverseFind('/');
  ASSERT_TRUE(second_resource_at.has_value());
  second_resource_at = second_resource_at.value() + 1;
  ByteString first_string = text_string.First(first_resource_at.value());
  ByteString mid_string = text_string.Substr(
      first_resource_at.value(),
      second_resource_at.value() - first_resource_at.value());
  ByteString last_string = text_string.Substr(second_resource_at.value());
  // q and Q must be outside the BT .. ET operations
  const ByteString kCompareString1 = "q .5 .7 .35 rg 1 .9 0 RG /";
  // Color RGB values used are integers divided by 255.
  const ByteString kCompareString2 = " gs BT 1 0 0 1 100 100 Tm /";
  const ByteString kCompareString3 =
      " 10 Tf 0 Tr [<48656C6C6F20576F726C64>] TJ ET Q\n";
  EXPECT_LT(kCompareString1.GetLength() + kCompareString2.GetLength() +
                kCompareString3.GetLength(),
            text_string.GetLength());
  EXPECT_EQ(kCompareString1, first_string.First(kCompareString1.GetLength()));
  EXPECT_EQ(kCompareString2, mid_string.Last(kCompareString2.GetLength()));
  EXPECT_EQ(kCompareString3, last_string.Last(kCompareString3.GetLength()));
  RetainPtr<const CPDF_Dictionary> external_gs = TestGetResource(
      &generator, "ExtGState",
      mid_string.AsStringView().First(mid_string.GetLength() -
                                      kCompareString2.GetLength()));
  ASSERT_TRUE(external_gs);
  EXPECT_EQ(0.5f, external_gs->GetFloatFor("ca"));
  EXPECT_EQ(0.8f, external_gs->GetFloatFor("CA"));
  RetainPtr<const CPDF_Dictionary> font_dict = TestGetResource(
      &generator, "Font",
      last_string.AsStringView().First(last_string.GetLength() -
                                       kCompareString3.GetLength()));
  ASSERT_TRUE(font_dict);
  EXPECT_EQ("Font", font_dict->GetNameFor("Type"));
  EXPECT_EQ("Type1", font_dict->GetNameFor("Subtype"));
  EXPECT_EQ("Times-Roman", font_dict->GetNameFor("BaseFont"));
}

TEST_F(CPDFPageContentGeneratorTest, ProcessText) {
  // Checking font whose font dictionary is already an indirect object.
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> pPageDict(doc->CreateNewPage(0));
  auto pTestPage = pdfium::MakeRetain<CPDF_Page>(doc.get(), pPageDict);
  CPDF_PageContentGenerator generator(pTestPage.Get());

  fxcrt::ostringstream buf;
  {
    // Set the text object font and text
    auto pTextObj = std::make_unique<CPDF_TextObject>();
    auto dict = doc->NewIndirect<CPDF_Dictionary>();
    dict->SetNewFor<CPDF_Name>("Type", "Font");
    dict->SetNewFor<CPDF_Name>("Subtype", "TrueType");

    RetainPtr<CPDF_Font> font = CPDF_Font::GetStockFont(doc.get(), "Arial");
    dict->SetNewFor<CPDF_Name>("BaseFont", font->GetBaseFontName());

    auto pDesc = doc->NewIndirect<CPDF_Dictionary>();
    pDesc->SetNewFor<CPDF_Name>("Type", "FontDescriptor");
    pDesc->SetNewFor<CPDF_Name>("FontName", font->GetBaseFontName());
    dict->SetNewFor<CPDF_Reference>("FontDescriptor", doc.get(),
                                    pDesc->GetObjNum());

    pTextObj->mutable_text_state().SetFont(
        CPDF_DocPageData::FromDocument(doc.get())->GetFont(dict));
    pTextObj->mutable_text_state().SetFontSize(15.5f);
    pTextObj->SetText("I am indirect");
    pTextObj->SetTextRenderMode(TextRenderingMode::MODE_FILL_CLIP);

    // Add a clipping path.
    auto pPath = std::make_unique<CPDF_Path>();
    pPath->AppendPoint(CFX_PointF(0, 0), CFX_Path::Point::Type::kMove);
    pPath->AppendPoint(CFX_PointF(5, 0), CFX_Path::Point::Type::kLine);
    pPath->AppendPoint(CFX_PointF(5, 4), CFX_Path::Point::Type::kLine);
    pPath->AppendPointAndClose(CFX_PointF(0, 4), CFX_Path::Point::Type::kLine);
    CPDF_ClipPath& clip_path = pTextObj->mutable_clip_path();
    clip_path.Emplace();
    clip_path.AppendPath(*pPath, CFX_FillRenderOptions::FillType::kEvenOdd);

    TestProcessText(&generator, &buf, pTextObj.get());
  }

  ByteString text_string(buf);
  auto first_resource_at = text_string.Find('/');
  ASSERT_TRUE(first_resource_at.has_value());
  first_resource_at = first_resource_at.value() + 1;
  ByteString first_string = text_string.First(first_resource_at.value());
  ByteString last_string = text_string.Substr(first_resource_at.value());
  // q and Q must be outside the BT .. ET operations
  ByteString compare_string1 = "q 0 0 5 4 re W* n BT /";
  ByteString compare_string2 =
      " 15.5 Tf 4 Tr [<4920616D20696E646972656374>] TJ ET Q\n";
  EXPECT_LT(compare_string1.GetLength() + compare_string2.GetLength(),
            text_string.GetLength());
  EXPECT_EQ(compare_string1, text_string.First(compare_string1.GetLength()));
  EXPECT_EQ(compare_string2, text_string.Last(compare_string2.GetLength()));
  RetainPtr<const CPDF_Dictionary> font_dict = TestGetResource(
      &generator, "Font",
      text_string.AsStringView().Substr(compare_string1.GetLength(),
                                        text_string.GetLength() -
                                            compare_string1.GetLength() -
                                            compare_string2.GetLength()));
  ASSERT_TRUE(font_dict);
  EXPECT_TRUE(font_dict->GetObjNum());
  EXPECT_EQ("Font", font_dict->GetNameFor("Type"));
  EXPECT_EQ("TrueType", font_dict->GetNameFor("Subtype"));
  EXPECT_EQ("Helvetica", font_dict->GetNameFor("BaseFont"));
  RetainPtr<const CPDF_Dictionary> font_desc =
      font_dict->GetDictFor("FontDescriptor");
  ASSERT_TRUE(font_desc);
  EXPECT_TRUE(font_desc->GetObjNum());
  EXPECT_EQ("FontDescriptor", font_desc->GetNameFor("Type"));
  EXPECT_EQ("Helvetica", font_desc->GetNameFor("FontName"));
}

TEST_F(CPDFPageContentGeneratorTest, ProcessEmptyForm) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();
  auto pStream =
      pdfium::MakeRetain<CPDF_Stream>(pdfium::MakeRetain<CPDF_Dictionary>());

  // Create an empty form.
  auto pTestForm = std::make_unique<CPDF_Form>(doc.get(), nullptr, pStream);
  pTestForm->ParseContent();
  ASSERT_EQ(CPDF_PageObjectHolder::ParseState::kParsed,
            pTestForm->GetParseState());

  // The generated stream for the empty form should be an empty string.
  CPDF_PageContentGenerator generator(pTestForm.get());
  fxcrt::ostringstream buf;
  EXPECT_FALSE(generator.ProcessPageObjects(&buf));
  EXPECT_EQ("", ByteString(buf));
}

TEST_F(CPDFPageContentGeneratorTest, ProcessFormWithPath) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();
  static constexpr uint8_t kContents[] =
      "q 3.102 4.6700001 m 5.4500012 .28999999 "
      "l 4.2399998 3.1499999 4.65 2.98 3.456 0.24 c 3.102 4.6700001 l h f Q\n";
  auto pStream = pdfium::MakeRetain<CPDF_Stream>(
      DataVector<uint8_t>(std::begin(kContents), std::end(kContents)),
      pdfium::MakeRetain<CPDF_Dictionary>());

  // Create a form with a non-empty stream.
  auto pTestForm = std::make_unique<CPDF_Form>(doc.get(), nullptr, pStream);
  pTestForm->ParseContent();
  ASSERT_EQ(CPDF_PageObjectHolder::ParseState::kParsed,
            pTestForm->GetParseState());

  CPDF_PageContentGenerator generator(pTestForm.get());
  fxcrt::ostringstream process_buf;
  ASSERT_TRUE(generator.ProcessPageObjects(&process_buf));
  EXPECT_EQ(
      "q 3.102 4.67 m 5.4500012 .29 l 4.24 3.1499999 "
      "4.65 2.98 3.456 .24 c 3.102 4.67 l h f Q\n",
      ByteString(process_buf));
}

TEST_F(CPDFPageContentGeneratorTest, ProcessContentMarksWithProperties) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page_dict(doc->CreateNewPage(0));
  auto test_page = pdfium::MakeRetain<CPDF_Page>(doc.get(), page_dict);

  auto path_obj = std::make_unique<CPDF_PathObject>();
  path_obj->set_filltype(CFX_FillRenderOptions::FillType::kWinding);
  path_obj->path().AppendRect(0, 0, 10, 10);
  path_obj->SetDirty(true);

  auto marks_dict = pdfium::MakeRetain<CPDF_Dictionary>();
  path_obj->GetContentMarks()->AddMarkWithPropertiesHolder(
      "M1", marks_dict, "Property Name With Space");

  test_page->AppendPageObject(std::move(path_obj));

  CPDF_PageContentGenerator generator(test_page.Get());
  fxcrt::ostringstream buf;
  EXPECT_TRUE(generator.ProcessPageObjects(&buf));
  ByteString content(buf);

  EXPECT_TRUE(content.Contains("/M1 /Property#20Name#20With#20Space BDC"));
}

TEST_F(CPDFPageContentGeneratorTest,
       GenerateContentWrapsStreamWithoutLeadingSave) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page_dict(doc->CreateNewPage(0));
  static constexpr ByteStringView kOriginalContents =
      "-100 Tz q 10 5 3 25 re f Q\n";
  auto original_stream =
      doc->NewIndirect<CPDF_Stream>(kOriginalContents.unsigned_span());
  page_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                       original_stream->GetObjNum());

  auto test_page = pdfium::MakeRetain<CPDF_Page>(doc.get(), page_dict);
  test_page->ParseContent();
  ASSERT_EQ(1u, test_page->GetPageObjectCount());
  EXPECT_EQ(0, test_page->GetPageObjectByIndex(0)->GetContentStream());

  auto path_obj = std::make_unique<CPDF_PathObject>();
  path_obj->set_filltype(CFX_FillRenderOptions::FillType::kWinding);
  path_obj->path().AppendRect(0, 0, 10, 10);
  path_obj->SetDirty(true);
  test_page->AppendPageObject(std::move(path_obj));

  CPDF_PageContentGenerator generator(test_page.Get());
  generator.GenerateContent();

  RetainPtr<const CPDF_Array> contents_array =
      page_dict->GetArrayFor("Contents");
  ASSERT_TRUE(contents_array);
  // TODO(crbug.com/578639452): GenerateContent() should wrap
  // `kOriginalContents` in "q\n" and "Q\n" streams so bottom-most graphics
  // state changes do not leak into the newly appended stream.
  ASSERT_EQ(2u, contents_array->size());

  EXPECT_EQ(kOriginalContents, GetStreamData(contents_array->GetStreamAt(0)));
  EXPECT_EQ(
      "q\n0 0 0 RG 0 0 0 rg 1 w 0 J 0 j\n/FXE1 gs q 0 0 10 10 re f Q\nQ\n",
      GetStreamData(contents_array->GetStreamAt(1)));

  ASSERT_EQ(2u, test_page->GetPageObjectCount());
  EXPECT_EQ(0, test_page->GetPageObjectByIndex(0)->GetContentStream());
  EXPECT_EQ(1, test_page->GetPageObjectByIndex(1)->GetContentStream());
}

TEST_F(CPDFPageContentGeneratorTest, GenerateContentBalancesUnmatchedSaves) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page_dict(doc->CreateNewPage(0));
  static constexpr ByteStringView kOriginalContents =
      "q -100 Tz q 10 5 3 25 re f Q\n";
  auto original_stream =
      doc->NewIndirect<CPDF_Stream>(kOriginalContents.unsigned_span());
  page_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                       original_stream->GetObjNum());

  auto test_page = pdfium::MakeRetain<CPDF_Page>(doc.get(), page_dict);
  test_page->ParseContent();
  ASSERT_EQ(1u, test_page->GetPageObjectCount());
  EXPECT_EQ(0, test_page->GetPageObjectByIndex(0)->GetContentStream());

  auto path_obj = std::make_unique<CPDF_PathObject>();
  path_obj->set_filltype(CFX_FillRenderOptions::FillType::kWinding);
  path_obj->path().AppendRect(0, 0, 10, 10);
  path_obj->SetDirty(true);
  test_page->AppendPageObject(std::move(path_obj));

  CPDF_PageContentGenerator generator(test_page.Get());
  generator.GenerateContent();

  RetainPtr<const CPDF_Array> contents_array =
      page_dict->GetArrayFor("Contents");
  ASSERT_TRUE(contents_array);
  // TODO(crbug.com/578639452): GenerateContent() should append a "Q\n" stream
  // before the new stream to close the unmatched "q" operator in
  // `kOriginalContents`.
  ASSERT_EQ(2u, contents_array->size());

  EXPECT_EQ(kOriginalContents, GetStreamData(contents_array->GetStreamAt(0)));
  EXPECT_EQ(
      "q\n0 0 0 RG 0 0 0 rg 1 w 0 J 0 j\n/FXE1 gs q 0 0 10 10 re f Q\nQ\n",
      GetStreamData(contents_array->GetStreamAt(1)));

  ASSERT_EQ(2u, test_page->GetPageObjectCount());
  EXPECT_EQ(0, test_page->GetPageObjectByIndex(0)->GetContentStream());
  EXPECT_EQ(1, test_page->GetPageObjectByIndex(1)->GetContentStream());
}

TEST_F(CPDFPageContentGeneratorTest,
       GenerateContentBalancesUnmatchedSavesWithCTM) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page_dict(doc->CreateNewPage(0));
  static constexpr ByteStringView kStream0 =
      "q 1 0 0 1 50 50 cm 10 5 3 25 re f\n";
  static constexpr ByteStringView kStream1 = "30 30 10 10 re f\n";
  auto stream0 = doc->NewIndirect<CPDF_Stream>(kStream0.unsigned_span());
  auto stream1 = doc->NewIndirect<CPDF_Stream>(kStream1.unsigned_span());
  auto contents = doc->NewIndirect<CPDF_Array>();
  contents->AppendNew<CPDF_Reference>(doc.get(), stream0->GetObjNum());
  contents->AppendNew<CPDF_Reference>(doc.get(), stream1->GetObjNum());
  page_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                       contents->GetObjNum());

  auto test_page = pdfium::MakeRetain<CPDF_Page>(doc.get(), page_dict);
  test_page->ParseContent();
  ASSERT_EQ(2u, test_page->GetPageObjectCount());
  EXPECT_EQ(0, test_page->GetPageObjectByIndex(0)->GetContentStream());
  EXPECT_EQ(1, test_page->GetPageObjectByIndex(1)->GetContentStream());

  auto path_obj = std::make_unique<CPDF_PathObject>();
  path_obj->set_filltype(CFX_FillRenderOptions::FillType::kWinding);
  path_obj->path().AppendRect(0, 0, 10, 10);
  path_obj->SetDirty(true);
  test_page->AppendPageObject(std::move(path_obj));

  {
    CPDF_PageContentGenerator generator(test_page.Get());
    generator.GenerateContent();
  }

  RetainPtr<const CPDF_Array> contents_array =
      page_dict->GetArrayFor("Contents");
  ASSERT_TRUE(contents_array);
  // TODO(crbug.com/578639452): GenerateContent() should append a "Q\n" stream
  // at index 2 to close the unmatched "q" operator and restore the CTM to
  // identity before appending the new stream.
  ASSERT_EQ(3u, contents_array->size());

  EXPECT_EQ(kStream0, GetStreamData(contents_array->GetStreamAt(0)));
  EXPECT_EQ(kStream1, GetStreamData(contents_array->GetStreamAt(1)));
  EXPECT_EQ(
      "q\n1 0 0 1 -50 -50 cm\n0 0 0 RG 0 0 0 rg 1 w 0 J 0 j\n/FXE1 gs "
      "q 0 0 10 10 re f Q\nQ\n",
      GetStreamData(contents_array->GetStreamAt(2)));

  // Stream 1 has no CTM operators of its own, so its end CTM must still match
  // stream 0's CTM even after a "Q\n" stream is appended at index 2.
  const CFX_Matrix expected_ctm(1, 0, 0, 1, 50, 50);
  EXPECT_EQ(expected_ctm, test_page->GetCTMAtEndOfStream(0));
  EXPECT_EQ(expected_ctm, test_page->GetCTMAtEndOfStream(1));
  // TODO(crbug.com/578639452): Once a "Q\n" stream is appended at index 2, its
  // end CTM should be the identity matrix instead of `expected_ctm`.
  EXPECT_EQ(expected_ctm, test_page->GetCTMAtEndOfStream(2));

  // Regenerating stream 1 must invert `expected_ctm` inside its own `q ... Q`,
  // without emitting a trailing `cm` operator after `Q`.
  test_page->GetPageObjectByIndex(1)->SetDirty(true);
  {
    CPDF_PageContentGenerator generator(test_page.Get());
    generator.GenerateContent();
  }

  // TODO(crbug.com/578639452): Should be 4 streams with "Q\n" at index 2 and
  // the new object's stream (without inverse `cm`) at index 3.
  ASSERT_EQ(3u, contents_array->size());
  EXPECT_EQ(kStream0, GetStreamData(contents_array->GetStreamAt(0)));
  EXPECT_EQ(
      "q\n1 0 0 1 -50 -50 cm\n0 0 0 RG 0 0 0 rg 1 w 0 J 0 j\n/FXE1 gs "
      "q 0 0 0 rg 0 0 0 RG 1 0 0 1 50 50 cm 30 30 10 10 re f Q\nQ\n",
      GetStreamData(contents_array->GetStreamAt(1)));
  EXPECT_EQ(
      "q\n1 0 0 1 -50 -50 cm\n0 0 0 RG 0 0 0 rg 1 w 0 J 0 j\n/FXE1 gs "
      "q 0 0 10 10 re f Q\nQ\n",
      GetStreamData(contents_array->GetStreamAt(2)));
}

TEST_F(CPDFPageContentGeneratorTest,
       GenerateContentRemovesStreamAndAddsNewObject) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page_dict(doc->CreateNewPage(0));
  static constexpr ByteStringView kStream0 = "q 10 5 3 25 re f Q\n";
  static constexpr ByteStringView kStream1 = "-100 Tz 30 30 10 10 re f\n";
  auto stream0 = doc->NewIndirect<CPDF_Stream>(kStream0.unsigned_span());
  auto stream1 = doc->NewIndirect<CPDF_Stream>(kStream1.unsigned_span());
  auto contents = doc->NewIndirect<CPDF_Array>();
  contents->AppendNew<CPDF_Reference>(doc.get(), stream0->GetObjNum());
  contents->AppendNew<CPDF_Reference>(doc.get(), stream1->GetObjNum());
  page_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                       contents->GetObjNum());

  auto test_page = pdfium::MakeRetain<CPDF_Page>(doc.get(), page_dict);
  test_page->ParseContent();
  ASSERT_EQ(2u, test_page->GetPageObjectCount());
  EXPECT_EQ(0, test_page->GetPageObjectByIndex(0)->GetContentStream());
  EXPECT_EQ(1, test_page->GetPageObjectByIndex(1)->GetContentStream());

  // Remove the only object from stream 0 so stream 0 will be deleted, and add
  // a new streamless object in the same GenerateContent() call.
  ASSERT_TRUE(test_page->RemovePageObject(test_page->GetPageObjectByIndex(0)));

  auto path_obj = std::make_unique<CPDF_PathObject>();
  path_obj->set_filltype(CFX_FillRenderOptions::FillType::kWinding);
  path_obj->path().AppendRect(0, 0, 10, 10);
  path_obj->SetDirty(true);
  test_page->AppendPageObject(std::move(path_obj));

  CPDF_PageContentGenerator generator(test_page.Get());
  generator.GenerateContent();

  RetainPtr<const CPDF_Array> contents_array =
      page_dict->GetArrayFor("Contents");
  ASSERT_TRUE(contents_array);
  // TODO(crbug.com/578639452): Deleting stream 0 makes `kStream1` (which lacks
  // a leading "q") the first stream. GenerateContent() should wrap `kStream1`
  // in "q\n" and "Q\n" streams before appending the newly added object's
  // stream.
  ASSERT_EQ(2u, contents_array->size());

  EXPECT_EQ(kStream1, GetStreamData(contents_array->GetStreamAt(0)));
  EXPECT_EQ(
      "q\n0 0 0 RG 0 0 0 rg 1 w 0 J 0 j\n/FXE1 gs q 0 0 10 10 re f Q\nQ\n",
      GetStreamData(contents_array->GetStreamAt(1)));

  ASSERT_EQ(2u, test_page->GetPageObjectCount());
  EXPECT_EQ(0, test_page->GetPageObjectByIndex(0)->GetContentStream());
  EXPECT_EQ(1, test_page->GetPageObjectByIndex(1)->GetContentStream());
}

TEST_F(CPDFPageContentGeneratorTest,
       GenerateContentClonesSharedIndirectResourcesAndSubDicts) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page1_dict(doc->CreateNewPage(0));
  RetainPtr<CPDF_Dictionary> page2_dict(doc->CreateNewPage(1));
  ASSERT_TRUE(page1_dict);
  ASSERT_TRUE(page2_dict);

  // Share an indirect /Resources dictionary whose /Font entry is itself an
  // indirect dictionary.
  RetainPtr<CPDF_Dictionary> font1 =
      CreateType1FontDict(doc.get(), "Times-Roman");
  RetainPtr<CPDF_Dictionary> font2 =
      CreateType1FontDict(doc.get(), "Helvetica");
  auto shared_font_dict = doc->NewIndirect<CPDF_Dictionary>();
  shared_font_dict->SetNewFor<CPDF_Reference>("F1", doc.get(),
                                              font1->GetObjNum());
  shared_font_dict->SetNewFor<CPDF_Reference>("F2", doc.get(),
                                              font2->GetObjNum());
  auto shared_resources = doc->NewIndirect<CPDF_Dictionary>();
  shared_resources->SetNewFor<CPDF_Reference>("Font", doc.get(),
                                              shared_font_dict->GetObjNum());

  static constexpr ByteStringView kContents =
      "BT 20 50 Td /F1 12 Tf (Hello) Tj 0 50 Td /F2 16 Tf (World) Tj ET\n";
  auto stream = doc->NewIndirect<CPDF_Stream>(kContents.unsigned_span());

  page1_dict->SetNewFor<CPDF_Reference>("Resources", doc.get(),
                                        shared_resources->GetObjNum());
  page1_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                        stream->GetObjNum());
  page2_dict->SetNewFor<CPDF_Reference>("Resources", doc.get(),
                                        shared_resources->GetObjNum());
  page2_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                        stream->GetObjNum());

  auto page1 = pdfium::MakeRetain<CPDF_Page>(doc.get(), page1_dict);
  page1->ParseContent();
  ASSERT_EQ(2u, page1->GetPageObjectCount());

  // Remove the text object that uses /F1 on page 1.
  ASSERT_TRUE(page1->RemovePageObject(page1->GetPageObjectByIndex(0)));
  {
    CPDF_PageContentGenerator generator(page1.Get());
    generator.GenerateContent();
  }

  RetainPtr<const CPDF_Dictionary> page1_resources =
      page1_dict->GetDictFor("Resources");
  ASSERT_TRUE(page1_resources);
  EXPECT_NE(shared_resources.Get(), page1_resources.Get());

  // Page 1's /Font entry must be detached from `shared_font_dict`, have /F1
  // removed, and map the regenerated text object's font (/FXF1) to `font2`.
  RetainPtr<const CPDF_Object> page1_font_entry =
      page1_resources->GetObjectFor("Font");
  ASSERT_TRUE(page1_font_entry);
  // TODO(crbug.com/571984145): Should be an inline copy of `shared_font_dict`
  // rather than a reference to an indirect copy.
  EXPECT_TRUE(page1_font_entry->IsReference());
  RetainPtr<const CPDF_Dictionary> page1_fonts =
      page1_resources->GetDictFor("Font");
  ASSERT_TRUE(page1_fonts);
  EXPECT_FALSE(page1_fonts->KeyExist("F1"));
  EXPECT_FALSE(page1_fonts->KeyExist("F2"));
  EXPECT_EQ(font2.Get(), page1_fonts->GetDictFor("FXF1").Get());

  // Page 2 and the original shared /Resources and /Font must remain intact.
  EXPECT_EQ(shared_resources.Get(), page2_dict->GetDictFor("Resources").Get());
  EXPECT_EQ(shared_font_dict.Get(), shared_resources->GetDictFor("Font").Get());
  EXPECT_TRUE(shared_font_dict->KeyExist("F1"));
  EXPECT_TRUE(shared_font_dict->KeyExist("F2"));

  // Subsequent edits on page 1 must reuse its owned /Resources without
  // allocating another copy.
  const uint32_t page1_resources_objnum = page1_resources->GetObjNum();
  ASSERT_TRUE(page1->RemovePageObject(page1->GetPageObjectByIndex(0)));
  {
    CPDF_PageContentGenerator generator(page1.Get());
    generator.GenerateContent();
  }
  EXPECT_EQ(page1_resources_objnum,
            page1_dict->GetDictFor("Resources")->GetObjNum());
  EXPECT_FALSE(page1_dict->GetDictFor("Resources")
                   ->GetDictFor("Font")
                   ->KeyExist("FXF1"));
  EXPECT_TRUE(shared_font_dict->KeyExist("F2"));
}

TEST_F(CPDFPageContentGeneratorTest,
       GenerateContentClonesSharedIndirectContentsArrayOnStreamUpdate) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page1_dict(doc->CreateNewPage(0));
  RetainPtr<CPDF_Dictionary> page2_dict(doc->CreateNewPage(1));
  ASSERT_TRUE(page1_dict);
  ASSERT_TRUE(page2_dict);

  static constexpr ByteStringView kStream0 =
      "10 10 20 20 re f 40 40 20 20 re f\n";
  static constexpr ByteStringView kStream1 = "70 70 10 10 re f\n";
  auto stream0 = doc->NewIndirect<CPDF_Stream>(kStream0.unsigned_span());
  auto stream1 = doc->NewIndirect<CPDF_Stream>(kStream1.unsigned_span());
  auto shared_contents = doc->NewIndirect<CPDF_Array>();
  shared_contents->AppendNew<CPDF_Reference>(doc.get(), stream0->GetObjNum());
  shared_contents->AppendNew<CPDF_Reference>(doc.get(), stream1->GetObjNum());

  page1_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                        shared_contents->GetObjNum());
  page2_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                        shared_contents->GetObjNum());

  auto page1 = pdfium::MakeRetain<CPDF_Page>(doc.get(), page1_dict);
  page1->ParseContent();
  ASSERT_EQ(3u, page1->GetPageObjectCount());

  // Remove one of the two objects in stream 0 so stream 0 is rewritten with
  // non-empty content rather than removed.
  ASSERT_TRUE(page1->RemovePageObject(page1->GetPageObjectByIndex(0)));
  {
    CPDF_PageContentGenerator generator(page1.Get());
    generator.GenerateContent();
  }

  RetainPtr<const CPDF_Array> page1_contents =
      page1_dict->GetArrayFor("Contents");
  ASSERT_TRUE(page1_contents);
  EXPECT_NE(shared_contents.Get(), page1_contents.Get());
  EXPECT_TRUE(page1_contents->IsInline());
  ASSERT_EQ(2u, page1_contents->size());
  // TODO(crbug.com/571984145): Page 1 should get its own copy of stream 0, as
  // page 2 also uses `stream0`.
  EXPECT_EQ(stream0.Get(), page1_contents->GetStreamAt(0).Get());
  EXPECT_EQ(stream1.Get(), page1_contents->GetStreamAt(1).Get());

  // Page 2's shared /Contents array and original stream 0 must be untouched.
  EXPECT_EQ(shared_contents.Get(), page2_dict->GetArrayFor("Contents").Get());
  EXPECT_EQ(stream0.Get(), shared_contents->GetStreamAt(0).Get());
  // TODO(crbug.com/571984145): Should be `kStream0`.
  EXPECT_EQ(
      "q\n0 0 0 RG 0 0 0 rg 1 w 0 J 0 j\n/FXE1 gs "
      "q 0 0 0 rg 0 0 0 RG 40 40 20 20 re f Q\nQ\n",
      GetStreamData(stream0));

  auto page2 = pdfium::MakeRetain<CPDF_Page>(doc.get(), page2_dict);
  page2->ParseContent();
  // TODO(crbug.com/571984145): Should be 3.
  EXPECT_EQ(2u, page2->GetPageObjectCount());

  // Updating page 1's now-owned stream 0 again must mutate in place without
  // creating additional indirect objects.
  const uint32_t last_obj_num = doc->GetLastObjNum();
  page1->GetPageObjectByIndex(0)->SetDirty(true);
  {
    CPDF_PageContentGenerator generator(page1.Get());
    generator.GenerateContent();
  }
  // TODO(crbug.com/571984145): Should be `last_obj_num`. Page 1 only gets its
  // own copy of stream 0 at this point.
  EXPECT_EQ(last_obj_num + 1, doc->GetLastObjNum());
}

TEST_F(CPDFPageContentGeneratorTest,
       GenerateContentClonesInheritedResourcesFromPagesNode) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page1_dict(doc->CreateNewPage(0));
  RetainPtr<CPDF_Dictionary> page2_dict(doc->CreateNewPage(1));
  ASSERT_TRUE(page1_dict);
  ASSERT_TRUE(page2_dict);

  // Move /Resources onto the shared /Pages parent node so both pages inherit
  // an inline /Resources dictionary.
  RetainPtr<CPDF_Dictionary> pages_dict =
      page1_dict->GetMutableDictFor("Parent");
  ASSERT_TRUE(pages_dict);
  ASSERT_EQ(pages_dict.Get(), page2_dict->GetDictFor("Parent").Get());
  page1_dict->RemoveFor("Resources");
  page2_dict->RemoveFor("Resources");

  RetainPtr<CPDF_Dictionary> font1 =
      CreateType1FontDict(doc.get(), "Times-Roman");
  RetainPtr<CPDF_Dictionary> font2 =
      CreateType1FontDict(doc.get(), "Helvetica");
  RetainPtr<CPDF_Dictionary> inherited_resources =
      pages_dict->SetNewFor<CPDF_Dictionary>("Resources");
  RetainPtr<CPDF_Dictionary> inherited_fonts =
      inherited_resources->SetNewFor<CPDF_Dictionary>("Font");
  inherited_fonts->SetNewFor<CPDF_Reference>("F1", doc.get(),
                                             font1->GetObjNum());
  inherited_fonts->SetNewFor<CPDF_Reference>("F2", doc.get(),
                                             font2->GetObjNum());

  static constexpr ByteStringView kContents =
      "BT 20 50 Td /F1 12 Tf (Hello) Tj 0 50 Td /F2 16 Tf (World) Tj ET\n";
  auto stream = doc->NewIndirect<CPDF_Stream>(kContents.unsigned_span());
  page1_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                        stream->GetObjNum());
  page2_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                        stream->GetObjNum());

  auto page1 = pdfium::MakeRetain<CPDF_Page>(doc.get(), page1_dict);
  page1->ParseContent();
  ASSERT_EQ(inherited_resources.Get(), page1->GetResources().Get());
  ASSERT_EQ(2u, page1->GetPageObjectCount());

  ASSERT_TRUE(page1->RemovePageObject(page1->GetPageObjectByIndex(0)));
  {
    CPDF_PageContentGenerator generator(page1.Get());
    generator.GenerateContent();
  }

  // Page 1 must receive its own /Resources dictionary without /F1, while
  // /Pages's inherited /Resources retains both /F1 and /F2 for page 2.
  RetainPtr<const CPDF_Dictionary> page1_resources =
      page1_dict->GetDictFor("Resources");
  ASSERT_TRUE(page1_resources);
  EXPECT_NE(inherited_resources.Get(), page1_resources.Get());
  RetainPtr<const CPDF_Dictionary> page1_fonts =
      page1_resources->GetDictFor("Font");
  ASSERT_TRUE(page1_fonts);
  EXPECT_FALSE(page1_fonts->KeyExist("F1"));
  EXPECT_FALSE(page1_fonts->KeyExist("F2"));
  EXPECT_EQ(font2.Get(), page1_fonts->GetDictFor("FXF1").Get());

  EXPECT_TRUE(inherited_fonts->KeyExist("F1"));
  EXPECT_TRUE(inherited_fonts->KeyExist("F2"));
}

TEST_F(CPDFPageContentGeneratorTest,
       GenerateContentFormInheritingOwnedPageResourcesDoesNotMutatePage) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page_dict(doc->CreateNewPage(0));
  ASSERT_TRUE(page_dict);

  RetainPtr<CPDF_Dictionary> font1 =
      CreateType1FontDict(doc.get(), "Times-Roman");
  RetainPtr<CPDF_Dictionary> font2 =
      CreateType1FontDict(doc.get(), "Helvetica");
  auto page_resources = doc->NewIndirect<CPDF_Dictionary>();
  RetainPtr<CPDF_Dictionary> page_fonts =
      page_resources->SetNewFor<CPDF_Dictionary>("Font");
  page_fonts->SetNewFor<CPDF_Reference>("F1", doc.get(), font1->GetObjNum());
  page_fonts->SetNewFor<CPDF_Reference>("F2", doc.get(), font2->GetObjNum());
  page_dict->SetNewFor<CPDF_Reference>("Resources", doc.get(),
                                       page_resources->GetObjNum());

  // Form XObject has no /Resources entry of its own and inherits the page's
  // owned /Resources dictionary.
  static constexpr ByteStringView kFormContents =
      "BT 20 50 Td /F1 12 Tf (Hello) Tj 0 50 Td /F2 16 Tf (World) Tj ET\n";
  auto form_dict = doc->New<CPDF_Dictionary>();
  form_dict->SetNewFor<CPDF_Name>("Type", "XObject");
  form_dict->SetNewFor<CPDF_Name>("Subtype", "Form");
  auto form_stream = doc->NewIndirect<CPDF_Stream>(
      DataVector<uint8_t>(kFormContents.unsigned_span().begin(),
                          kFormContents.unsigned_span().end()),
      std::move(form_dict));

  auto form =
      std::make_unique<CPDF_Form>(doc.get(), page_resources, form_stream);
  form->ParseContent();
  ASSERT_EQ(page_resources.Get(), form->GetResources().Get());
  ASSERT_EQ(2u, form->GetPageObjectCount());

  ASSERT_TRUE(form->RemovePageObject(form->GetPageObjectByIndex(0)));
  {
    CPDF_PageContentGenerator generator(form.get());
    generator.GenerateContent();
  }

  // The form must clone its own /Resources instead of mutating the parent
  // page's owned /Resources dictionary.
  // TODO(crbug.com/571984145): The form should have its own /Resources with
  // /FXF1 as its only font, and `page_fonts` should still have /F1 and /F2.
  EXPECT_FALSE(form_stream->GetDict()->KeyExist("Resources"));
  EXPECT_FALSE(page_fonts->KeyExist("F1"));
  EXPECT_FALSE(page_fonts->KeyExist("F2"));
  EXPECT_EQ(font2.Get(), page_fonts->GetDictFor("FXF1").Get());
}

// TODO(crbug.com/571984145): Fix crash and enable.
TEST_F(CPDFPageContentGeneratorTest,
       DISABLED_GenerateContentRestoresRemovedResourceWhenSubDictMissing) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  doc->CreateNewDoc();

  RetainPtr<CPDF_Dictionary> page_dict(doc->CreateNewPage(0));
  ASSERT_TRUE(page_dict);

  RetainPtr<CPDF_Dictionary> font1 =
      CreateType1FontDict(doc.get(), "Times-Roman");
  RetainPtr<CPDF_Dictionary> resources =
      page_dict->SetNewFor<CPDF_Dictionary>("Resources");
  RetainPtr<CPDF_Dictionary> fonts =
      resources->SetNewFor<CPDF_Dictionary>("Font");
  fonts->SetNewFor<CPDF_Reference>("F1", doc.get(), font1->GetObjNum());

  // Keep a second object in stream 0 so stream 0 is not deleted when
  // `text_obj` is deactivated, keeping `text_obj` on stream 0 and `path_obj`
  // on stream 1.
  static constexpr ByteStringView kStream0 =
      "BT 20 50 Td /F1 12 Tf (Hello) Tj ET 5 5 5 5 re f\n";
  static constexpr ByteStringView kStream1 = "10 10 20 20 re f\n";
  auto stream0 = doc->NewIndirect<CPDF_Stream>(kStream0.unsigned_span());
  auto stream1 = doc->NewIndirect<CPDF_Stream>(kStream1.unsigned_span());
  auto contents = doc->NewIndirect<CPDF_Array>();
  contents->AppendNew<CPDF_Reference>(doc.get(), stream0->GetObjNum());
  contents->AppendNew<CPDF_Reference>(doc.get(), stream1->GetObjNum());
  page_dict->SetNewFor<CPDF_Reference>("Contents", doc.get(),
                                       contents->GetObjNum());

  auto page = pdfium::MakeRetain<CPDF_Page>(doc.get(), page_dict);
  page->ParseContent();
  ASSERT_EQ(3u, page->GetPageObjectCount());

  // Deactivate the text object in stream 0 so /F1 is removed and saved in
  // `all_removed_resources_map`.
  CPDF_PageObject* text_obj = page->GetPageObjectByIndex(0);
  CPDF_PageObject* path_obj = page->GetPageObjectByIndex(2);
  ASSERT_EQ("F1", text_obj->GetResourceName());
  ASSERT_EQ(0, text_obj->GetContentStream());
  ASSERT_EQ(1, path_obj->GetContentStream());
  text_obj->SetIsActive(false);
  text_obj->SetDirty(true);
  {
    CPDF_PageContentGenerator generator(page.Get());
    generator.GenerateContent();
  }
  ASSERT_FALSE(page->GetResources()->GetDictFor("Font")->KeyExist("F1"));

  // Delete the now-empty /Font sub-dictionary completely. Reactivate `text_obj`
  // without marking stream 0 dirty, and mark `path_obj` dirty so
  // UpdateResourcesDict() must restore /F1 into a missing /Font sub-dict
  // without crashing.
  page->GetMutableResources()->RemoveFor("Font");
  ASSERT_FALSE(page->GetResources()->GetDictFor("Font"));

  text_obj->SetIsActive(true);
  text_obj->SetDirty(false);
  path_obj->SetDirty(true);
  {
    CPDF_PageContentGenerator generator(page.Get());
    generator.GenerateContent();
  }
  RetainPtr<const CPDF_Dictionary> restored_fonts =
      page->GetResources()->GetDictFor("Font");
  ASSERT_TRUE(restored_fonts);
  EXPECT_EQ(font1.Get(), restored_fonts->GetDictFor("F1").Get());
}
