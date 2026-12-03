// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/page/cpdf_streamcontentparser.h"

#include <utility>
#include <vector>

#include "core/fpdfapi/page/cpdf_clippath.h"
#include "core/fpdfapi/page/cpdf_page.h"
#include "core/fpdfapi/page/cpdf_pageobject.h"
#include "core/fpdfapi/page/cpdf_path.h"
#include "core/fpdfapi/page/cpdf_pathobject.h"
#include "core/fpdfapi/page/test_with_page_module.h"
#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_reference.h"
#include "core/fpdfapi/parser/cpdf_stream.h"
#include "core/fpdfapi/parser/cpdf_test_document.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/fx_coordinates.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxge/cfx_path.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

// Parses `contents` as the content stream of a new page in `doc`.
RetainPtr<CPDF_Page> ParsePage(CPDF_TestDocument& doc,
                               ByteStringView contents) {
  RetainPtr<CPDF_Dictionary> page_dict(doc.CreateNewPage(0));
  auto stream = doc.NewIndirect<CPDF_Stream>(contents.unsigned_span());
  page_dict->SetNewFor<CPDF_Reference>("Contents", &doc, stream->GetObjNum());
  auto page = pdfium::MakeRetain<CPDF_Page>(&doc, std::move(page_dict));
  page->ParseContent();
  return page;
}

}  // namespace

TEST(CPDFStreamContentParserTest, PDFFindKeyAbbreviation) {
  EXPECT_EQ(ByteStringView("BitsPerComponent"),
            CPDF_StreamContentParser::FindKeyAbbreviationForTesting(
                ByteStringView("BPC")));
  EXPECT_EQ(ByteStringView("Width"),
            CPDF_StreamContentParser::FindKeyAbbreviationForTesting(
                ByteStringView("W")));
  EXPECT_EQ(ByteStringView(""),
            CPDF_StreamContentParser::FindKeyAbbreviationForTesting(
                ByteStringView("")));
  EXPECT_EQ(ByteStringView(""),
            CPDF_StreamContentParser::FindKeyAbbreviationForTesting(
                ByteStringView("NoInList")));
  // Prefix should not match.
  EXPECT_EQ(ByteStringView(""),
            CPDF_StreamContentParser::FindKeyAbbreviationForTesting(
                ByteStringView("WW")));
}

TEST(CPDFStreamContentParserTest, PDFFindValueAbbreviation) {
  EXPECT_EQ(ByteStringView("DeviceGray"),
            CPDF_StreamContentParser::FindValueAbbreviationForTesting(
                ByteStringView("G")));
  EXPECT_EQ(ByteStringView("DCTDecode"),
            CPDF_StreamContentParser::FindValueAbbreviationForTesting(
                ByteStringView("DCT")));
  EXPECT_EQ(ByteStringView(""),
            CPDF_StreamContentParser::FindValueAbbreviationForTesting(
                ByteStringView("")));
  EXPECT_EQ(ByteStringView(""),
            CPDF_StreamContentParser::FindValueAbbreviationForTesting(
                ByteStringView("NoInList")));
  // Prefix should not match.
  EXPECT_EQ(ByteStringView(""),
            CPDF_StreamContentParser::FindValueAbbreviationForTesting(
                ByteStringView("II")));
}

using CPDFStreamContentParserPathTest = TestWithPageModule;

TEST_F(CPDFStreamContentParserPathTest, PathsDoNotKeepPointsOfPreviousPaths) {
  static constexpr struct {
    const char* previous_path;
    bool is_clip;
  } kTestCases[] = {
      {"0 0 m 1 0 l 2 0 l S", false},  // Drawn.
      {"0 0 10 10 re n", false},       // Ended without painting or clipping.
      {"5 5 m h S", false},   // Closed single point, butt line cap: not drawn.
      {"6 6 m h W n", true},  // Closed single point used as a clip.
  };
  for (const auto& test_case : kTestCases) {
    SCOPED_TRACE(test_case.previous_path);
    CPDF_TestDocument doc;
    doc.CreateNewDoc();
    const ByteString contents =
        ByteString(test_case.previous_path) + " 9 9 m 8 8 l S\n";
    RetainPtr<CPDF_Page> page = ParsePage(doc, contents.AsStringView());
    ASSERT_GT(page->GetPageObjectCount(), 0u);

    // The last path must only have its own points. The path before it may
    // only leave a clip behind.
    const CPDF_PathObject* path_obj =
        page->GetPageObjectByIndex(page->GetPageObjectCount() - 1)->AsPath();
    ASSERT_TRUE(path_obj);
    const std::vector<CFX_Path::Point>& points = path_obj->path().GetPoints();
    ASSERT_EQ(2u, points.size());
    EXPECT_EQ(CFX_PointF(9, 9), points[0].point_);
    EXPECT_EQ(CFX_PointF(8, 8), points[1].point_);
    EXPECT_EQ(test_case.is_clip, path_obj->clip_path().HasRef());
  }
}

TEST_F(CPDFStreamContentParserPathTest, PathPointsCapacity) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  // The number of points is not a power of 2. Otherwise a path that is built
  // one point at a time would also end up with no unused capacity.
  RetainPtr<CPDF_Page> page =
      ParsePage(doc, "0 0 m 1 0 l 2 0 l 3 0 l 4 0 l S\n");
  ASSERT_EQ(1u, page->GetPageObjectCount());

  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  const std::vector<CFX_Path::Point>& points = path_obj->path().GetPoints();
  ASSERT_EQ(5u, points.size());
  // TODO(crbug.com/590912232): Should have no unused capacity. The path is
  // built one point at a time, instead of copying all of its points at once.
  EXPECT_GT(points.capacity(), points.size());
}
