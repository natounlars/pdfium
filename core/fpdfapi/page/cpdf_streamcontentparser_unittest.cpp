// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/page/cpdf_streamcontentparser.h"

#include <stddef.h>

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
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxge/cfx_path.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

using PointType = CFX_Path::Point::Type;

struct ExpectedPoint {
  float x;
  float y;
  PointType type;
  bool close;
};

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

void ExpectPoints(pdfium::span<const ExpectedPoint> expected,
                  pdfium::span<const CFX_Path::Point> actual) {
  ASSERT_EQ(expected.size(), actual.size());
  for (size_t i = 0; i < expected.size(); ++i) {
    SCOPED_TRACE(testing::Message() << "Point " << i);
    EXPECT_FLOAT_EQ(expected[i].x, actual[i].point_.x);
    EXPECT_FLOAT_EQ(expected[i].y, actual[i].point_.y);
    EXPECT_EQ(expected[i].type, actual[i].type_);
    EXPECT_EQ(expected[i].close, actual[i].close_figure_);
  }
}

// The points of the path that CFX_Path::AppendRect(0, 0, 0, 0) creates.
constexpr ExpectedPoint kEmptyRectPoints[] = {
    {0, 0, PointType::kMove, false}, {0, 0, PointType::kLine, false},
    {0, 0, PointType::kLine, false}, {0, 0, PointType::kLine, false},
    {0, 0, PointType::kLine, true},
};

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

TEST_F(CPDFStreamContentParserPathTest, ConsecutivePaths) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  RetainPtr<CPDF_Page> page =
      ParsePage(doc, "0 0 m 1 0 l 2 0 l 3 0 l 4 0 l S 9 9 m 8 8 l S\n");
  ASSERT_EQ(2u, page->GetPageObjectCount());

  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  static constexpr ExpectedPoint kExpectedFirst[] = {
      {0, 0, PointType::kMove, false}, {1, 0, PointType::kLine, false},
      {2, 0, PointType::kLine, false}, {3, 0, PointType::kLine, false},
      {4, 0, PointType::kLine, false},
  };
  ExpectPoints(kExpectedFirst, path_obj->path().GetPoints());

  // The second path is shorter than the first, and must not contain any of
  // its points.
  path_obj = page->GetPageObjectByIndex(1)->AsPath();
  ASSERT_TRUE(path_obj);
  static constexpr ExpectedPoint kExpectedSecond[] = {
      {9, 9, PointType::kMove, false},
      {8, 8, PointType::kLine, false},
  };
  ExpectPoints(kExpectedSecond, path_obj->path().GetPoints());
}

TEST_F(CPDFStreamContentParserPathTest, DiscardedPathsLeaveNoPoints) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  // The first path is ended with `n` without clipping. The second is a closed
  // single point with a butt line cap, which is not drawn. The third is a
  // closed single point used as a clip. None of them may leave points behind
  // for the fourth path.
  RetainPtr<CPDF_Page> page =
      ParsePage(doc, "0 0 10 10 re n 5 5 m h S 6 6 m h W n 9 9 m 8 8 l S\n");
  ASSERT_EQ(1u, page->GetPageObjectCount());

  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  static constexpr ExpectedPoint kExpected[] = {
      {9, 9, PointType::kMove, false},
      {8, 8, PointType::kLine, false},
  };
  ExpectPoints(kExpected, path_obj->path().GetPoints());

  const CPDF_ClipPath& clip_path = path_obj->clip_path();
  ASSERT_TRUE(clip_path.HasRef());
  ASSERT_EQ(1u, clip_path.GetPathCount());
  ExpectPoints(kEmptyRectPoints, clip_path.GetPath(0).GetPoints());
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
