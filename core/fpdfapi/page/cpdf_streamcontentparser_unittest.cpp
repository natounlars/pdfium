// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/page/cpdf_streamcontentparser.h"

#include <stddef.h>

#include <utility>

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
#include "core/fxge/cfx_fillrenderoptions.h"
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

TEST_F(CPDFStreamContentParserPathTest, Rectangle) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  RetainPtr<CPDF_Page> page = ParsePage(doc, "10 20 30 40 re f\n");
  ASSERT_EQ(1u, page->GetPageObjectCount());

  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  EXPECT_FALSE(path_obj->stroke());
  EXPECT_TRUE(path_obj->has_winding_filltype());
  EXPECT_FALSE(path_obj->clip_path().HasRef());
  static constexpr ExpectedPoint kExpected[] = {
      {10, 20, PointType::kMove, false}, {40, 20, PointType::kLine, false},
      {40, 60, PointType::kLine, false}, {10, 60, PointType::kLine, false},
      {10, 20, PointType::kLine, true},
  };
  ExpectPoints(kExpected, path_obj->path().GetPoints());
}

TEST_F(CPDFStreamContentParserPathTest, ClosedPolyline) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  RetainPtr<CPDF_Page> page = ParsePage(doc, "0 0 m 10 0 l 10 10 l h S\n");
  ASSERT_EQ(1u, page->GetPageObjectCount());

  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  EXPECT_TRUE(path_obj->stroke());
  EXPECT_TRUE(path_obj->has_no_filltype());
  static constexpr ExpectedPoint kExpected[] = {
      {0, 0, PointType::kMove, false},
      {10, 0, PointType::kLine, false},
      {10, 10, PointType::kLine, false},
      {0, 0, PointType::kLine, true},
  };
  ExpectPoints(kExpected, path_obj->path().GetPoints());
}

TEST_F(CPDFStreamContentParserPathTest, Bezier) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  RetainPtr<CPDF_Page> page = ParsePage(doc, "0 0 m 1 2 3 4 5 6 c S\n");
  ASSERT_EQ(1u, page->GetPageObjectCount());

  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  static constexpr ExpectedPoint kExpected[] = {
      {0, 0, PointType::kMove, false},
      {1, 2, PointType::kBezier, false},
      {3, 4, PointType::kBezier, false},
      {5, 6, PointType::kBezier, false},
  };
  ExpectPoints(kExpected, path_obj->path().GetPoints());
}

TEST_F(CPDFStreamContentParserPathTest, TrailingMoveToIsDropped) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  RetainPtr<CPDF_Page> page = ParsePage(doc, "0 0 m 10 0 l 20 20 m S\n");
  ASSERT_EQ(1u, page->GetPageObjectCount());

  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  static constexpr ExpectedPoint kExpected[] = {
      {0, 0, PointType::kMove, false},
      {10, 0, PointType::kLine, false},
  };
  ExpectPoints(kExpected, path_obj->path().GetPoints());
}

TEST_F(CPDFStreamContentParserPathTest, ClosedSinglePointWithRoundCap) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  RetainPtr<CPDF_Page> page = ParsePage(doc, "1 J 5 5 m h S\n");
  ASSERT_EQ(1u, page->GetPageObjectCount());

  // With a round line cap, a point that is immediately closed is drawn as a
  // closed line from the point to itself.
  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  static constexpr ExpectedPoint kExpected[] = {
      {5, 5, PointType::kMove, false},
      {5, 5, PointType::kLine, true},
  };
  ExpectPoints(kExpected, path_obj->path().GetPoints());
}

TEST_F(CPDFStreamContentParserPathTest, SinglePointsAreNotDrawn) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  // Painting without a path, an open single point, and a closed single point
  // with the default butt line cap all produce nothing.
  RetainPtr<CPDF_Page> page = ParsePage(doc, "S 5 5 m S 6 6 m h S\n");
  EXPECT_EQ(0u, page->GetPageObjectCount());
}

TEST_F(CPDFStreamContentParserPathTest, ClipOnlyPath) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  RetainPtr<CPDF_Page> page =
      ParsePage(doc, "0 0 10 10 re W n 20 20 5 5 re f\n");
  ASSERT_EQ(1u, page->GetPageObjectCount());

  // The first path is only a clip. It applies to the second path.
  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  static constexpr ExpectedPoint kExpected[] = {
      {20, 20, PointType::kMove, false}, {25, 20, PointType::kLine, false},
      {25, 25, PointType::kLine, false}, {20, 25, PointType::kLine, false},
      {20, 20, PointType::kLine, true},
  };
  ExpectPoints(kExpected, path_obj->path().GetPoints());

  const CPDF_ClipPath& clip_path = path_obj->clip_path();
  ASSERT_TRUE(clip_path.HasRef());
  ASSERT_EQ(1u, clip_path.GetPathCount());
  EXPECT_EQ(CFX_FillRenderOptions::FillType::kWinding,
            clip_path.GetClipType(0));
  static constexpr ExpectedPoint kExpectedClip[] = {
      {0, 0, PointType::kMove, false},   {10, 0, PointType::kLine, false},
      {10, 10, PointType::kLine, false}, {0, 10, PointType::kLine, false},
      {0, 0, PointType::kLine, true},
  };
  ExpectPoints(kExpectedClip, clip_path.GetPath(0).GetPoints());
}

TEST_F(CPDFStreamContentParserPathTest, SinglePointClipPath) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  RetainPtr<CPDF_Page> page = ParsePage(doc, "5 5 m W* n 20 20 5 5 re f\n");
  ASSERT_EQ(1u, page->GetPageObjectCount());

  // A single point used as a clip becomes an empty rectangle.
  const CPDF_ClipPath& clip_path = page->GetPageObjectByIndex(0)->clip_path();
  ASSERT_TRUE(clip_path.HasRef());
  ASSERT_EQ(1u, clip_path.GetPathCount());
  EXPECT_EQ(CFX_FillRenderOptions::FillType::kWinding,
            clip_path.GetClipType(0));
  ExpectPoints(kEmptyRectPoints, clip_path.GetPath(0).GetPoints());
}

TEST_F(CPDFStreamContentParserPathTest, FilledClipPathWithMatrix) {
  CPDF_TestDocument doc;
  doc.CreateNewDoc();
  // The second path is outside the clip. Otherwise the clip would be removed
  // from it for being redundant.
  RetainPtr<CPDF_Page> page =
      ParsePage(doc, "2 0 0 2 0 0 cm 0 0 10 10 re W f 30 30 2 2 re f\n");
  ASSERT_EQ(2u, page->GetPageObjectCount());

  // The first path is both filled and used as a clip. The filled path keeps
  // its points, and the clip is a separate, transformed copy of them.
  const CPDF_PathObject* path_obj = page->GetPageObjectByIndex(0)->AsPath();
  ASSERT_TRUE(path_obj);
  EXPECT_FALSE(path_obj->clip_path().HasRef());
  static constexpr ExpectedPoint kExpected[] = {
      {0, 0, PointType::kMove, false},   {10, 0, PointType::kLine, false},
      {10, 10, PointType::kLine, false}, {0, 10, PointType::kLine, false},
      {0, 0, PointType::kLine, true},
  };
  ExpectPoints(kExpected, path_obj->path().GetPoints());

  const CPDF_ClipPath& clip_path = page->GetPageObjectByIndex(1)->clip_path();
  ASSERT_TRUE(clip_path.HasRef());
  ASSERT_EQ(1u, clip_path.GetPathCount());
  static constexpr ExpectedPoint kExpectedClip[] = {
      {0, 0, PointType::kMove, false},   {20, 0, PointType::kLine, false},
      {20, 20, PointType::kLine, false}, {0, 20, PointType::kLine, false},
      {0, 0, PointType::kLine, true},
  };
  ExpectPoints(kExpectedClip, clip_path.GetPath(0).GetPoints());
}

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
