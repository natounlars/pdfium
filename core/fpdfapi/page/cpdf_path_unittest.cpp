// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/page/cpdf_path.h"

#include <vector>

#include "core/fxcrt/fx_coordinates.h"
#include "core/fxcrt/span.h"
#include "core/fxge/cfx_path.h"
#include "testing/gtest/include/gtest/gtest.h"

TEST(CPDFPath, AppendPoint) {
  CPDF_Path path;
  EXPECT_FALSE(path.HasRef());

  path.AppendPoint({1, 2}, CFX_Path::Point::Type::kMove);
  ASSERT_TRUE(path.HasRef());
  path.AppendPoint({3, 4}, CFX_Path::Point::Type::kBezier);
  path.AppendPointAndClose({5, 6}, CFX_Path::Point::Type::kLine);

  const std::vector<CFX_Path::Point>& points = path.GetPoints();
  ASSERT_EQ(3u, points.size());
  EXPECT_EQ(CFX_PointF(1, 2), points[0].point_);
  EXPECT_EQ(CFX_Path::Point::Type::kMove, points[0].type_);
  EXPECT_FALSE(points[0].close_figure_);
  EXPECT_EQ(CFX_PointF(3, 4), points[1].point_);
  EXPECT_EQ(CFX_Path::Point::Type::kBezier, points[1].type_);
  EXPECT_FALSE(points[1].close_figure_);
  EXPECT_EQ(CFX_PointF(5, 6), points[2].point_);
  EXPECT_EQ(CFX_Path::Point::Type::kLine, points[2].type_);
  EXPECT_TRUE(points[2].close_figure_);
}

TEST(CPDFPath, AppendPoints) {
  CFX_Path src;
  src.AppendPoint({1, 2}, CFX_Path::Point::Type::kMove);
  src.AppendPointAndClose({3, 4}, CFX_Path::Point::Type::kLine);

  {
    CPDF_Path empty_path;
    empty_path.AppendPoints({});
    ASSERT_TRUE(empty_path.HasRef());
    EXPECT_TRUE(empty_path.GetPoints().empty());
  }

  CPDF_Path path;
  path.AppendPoints(src.GetPoints());
  ASSERT_TRUE(path.HasRef());
  ASSERT_EQ(2u, path.GetPoints().size());
  EXPECT_EQ(CFX_PointF(1, 2), path.GetPoints()[0].point_);
  EXPECT_EQ(CFX_Path::Point::Type::kMove, path.GetPoints()[0].type_);
  EXPECT_FALSE(path.GetPoints()[0].close_figure_);
  EXPECT_EQ(CFX_PointF(3, 4), path.GetPoints()[1].point_);
  EXPECT_EQ(CFX_Path::Point::Type::kLine, path.GetPoints()[1].type_);
  EXPECT_TRUE(path.GetPoints()[1].close_figure_);

  // Appending to a path with points keeps the existing points.
  path.AppendPoints(pdfium::span(src.GetPoints()).first(1u));
  ASSERT_EQ(3u, path.GetPoints().size());
  EXPECT_EQ(CFX_PointF(3, 4), path.GetPoints()[1].point_);
  EXPECT_EQ(CFX_PointF(1, 2), path.GetPoints()[2].point_);
  EXPECT_EQ(CFX_Path::Point::Type::kMove, path.GetPoints()[2].type_);
  EXPECT_FALSE(path.GetPoints()[2].close_figure_);

  path.AppendPoints({});
  EXPECT_EQ(3u, path.GetPoints().size());
}

TEST(CPDFPath, AppendingDoesNotChangeCopies) {
  CPDF_Path path;
  path.AppendPoint({1, 2}, CFX_Path::Point::Type::kMove);

  {
    CPDF_Path copy = path;
    copy.AppendPoint({3, 4}, CFX_Path::Point::Type::kLine);
    EXPECT_EQ(2u, copy.GetPoints().size());
    EXPECT_EQ(1u, path.GetPoints().size());
  }
  {
    CPDF_Path copy = path;
    copy.AppendPointAndClose({3, 4}, CFX_Path::Point::Type::kLine);
    EXPECT_EQ(2u, copy.GetPoints().size());
    EXPECT_EQ(1u, path.GetPoints().size());
  }
  {
    CPDF_Path copy = path;
    copy.AppendPoints(path.GetPoints());
    EXPECT_EQ(2u, copy.GetPoints().size());
    EXPECT_EQ(1u, path.GetPoints().size());
  }

  // The original can still be appended to after the copies are gone.
  path.AppendPoint({5, 6}, CFX_Path::Point::Type::kLine);
  ASSERT_EQ(2u, path.GetPoints().size());
  EXPECT_EQ(CFX_PointF(1, 2), path.GetPoints()[0].point_);
  EXPECT_EQ(CFX_PointF(5, 6), path.GetPoints()[1].point_);
}
