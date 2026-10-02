// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfdoc/cpdf_annot_utils.h"

#include <vector>

#include "core/fpdfapi/parser/cpdf_array.h"
#include "core/fpdfapi/parser/cpdf_boolean.h"
#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_name.h"
#include "core/fpdfapi/parser/cpdf_number.h"
#include "core/fpdfapi/parser/cpdf_string.h"
#include "core/fxcrt/retain_ptr.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace fpdfdoc {

namespace {

RetainPtr<CPDF_Array> CreateQuadPointArrayFromVector(
    const std::vector<int>& points) {
  auto array = pdfium::MakeRetain<CPDF_Array>();
  for (float point : points) {
    array->AppendNew<CPDF_Number>(point);
  }
  return array;
}

}  // namespace

TEST(CPDFAnnotUtilsTest, RectFromQuadPointsArray) {
  RetainPtr<CPDF_Array> array = CreateQuadPointArrayFromVector(
      {0, 1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2, 1});
  CFX_FloatRect rect = RectFromQuadPointsArray(array.Get(), 0);
  EXPECT_EQ(4.0f, rect.left);
  EXPECT_EQ(5.0f, rect.bottom);
  EXPECT_EQ(2.0f, rect.right);
  EXPECT_EQ(3.0f, rect.top);

  rect = RectFromQuadPointsArray(array.Get(), 1);
  EXPECT_EQ(4.0f, rect.left);
  EXPECT_EQ(3.0f, rect.bottom);
  EXPECT_EQ(6.0f, rect.right);
  EXPECT_EQ(5.0f, rect.top);
}

TEST(CPDFAnnotUtilsTest, BoundingRectFromQuadPoints) {
  auto dict = pdfium::MakeRetain<CPDF_Dictionary>();
  CFX_FloatRect rect = BoundingRectFromQuadPoints(dict.Get());
  EXPECT_EQ(0.0f, rect.left);
  EXPECT_EQ(0.0f, rect.bottom);
  EXPECT_EQ(0.0f, rect.right);
  EXPECT_EQ(0.0f, rect.top);

  dict->SetFor("QuadPoints", CreateQuadPointArrayFromVector({0, 1, 2}));
  rect = BoundingRectFromQuadPoints(dict.Get());
  EXPECT_EQ(0.0f, rect.left);
  EXPECT_EQ(0.0f, rect.bottom);
  EXPECT_EQ(0.0f, rect.right);
  EXPECT_EQ(0.0f, rect.top);

  dict->SetFor("QuadPoints",
               CreateQuadPointArrayFromVector({0, 1, 2, 3, 4, 5, 6, 7}));
  rect = BoundingRectFromQuadPoints(dict.Get());
  EXPECT_EQ(4.0f, rect.left);
  EXPECT_EQ(5.0f, rect.bottom);
  EXPECT_EQ(2.0f, rect.right);
  EXPECT_EQ(3.0f, rect.top);

  dict->SetFor("QuadPoints", CreateQuadPointArrayFromVector(
                                 {0, 1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5,
                                  4, 3, 2, 1, 9, 2, 5, 7, 3, 6, 4, 1}));
  rect = BoundingRectFromQuadPoints(dict.Get());
  EXPECT_EQ(2.0f, rect.left);
  EXPECT_EQ(3.0f, rect.bottom);
  EXPECT_EQ(6.0f, rect.right);
  EXPECT_EQ(7.0f, rect.top);
}

TEST(CPDFAnnotUtilsTest, RectFromQuadPoints) {
  auto dict = pdfium::MakeRetain<CPDF_Dictionary>();
  CFX_FloatRect rect = RectFromQuadPoints(dict.Get(), 0);
  EXPECT_EQ(0.0f, rect.left);
  EXPECT_EQ(0.0f, rect.bottom);
  EXPECT_EQ(0.0f, rect.right);
  EXPECT_EQ(0.0f, rect.top);
  rect = RectFromQuadPoints(dict.Get(), 5);
  EXPECT_EQ(0.0f, rect.left);
  EXPECT_EQ(0.0f, rect.bottom);
  EXPECT_EQ(0.0f, rect.right);
  EXPECT_EQ(0.0f, rect.top);

  dict->SetFor("QuadPoints",
               CreateQuadPointArrayFromVector({0, 1, 2, 3, 4, 5, 6, 7}));
  rect = RectFromQuadPoints(dict.Get(), 0);
  EXPECT_EQ(4.0f, rect.left);
  EXPECT_EQ(5.0f, rect.bottom);
  EXPECT_EQ(2.0f, rect.right);
  EXPECT_EQ(3.0f, rect.top);
  rect = RectFromQuadPoints(dict.Get(), 5);
  EXPECT_EQ(0.0f, rect.left);
  EXPECT_EQ(0.0f, rect.bottom);
  EXPECT_EQ(0.0f, rect.right);
  EXPECT_EQ(0.0f, rect.top);

  dict->SetFor("QuadPoints", CreateQuadPointArrayFromVector(
                                 {0, 1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5,
                                  4, 3, 2, 1, 9, 2, 5, 7, 3, 6, 4, 1}));
  rect = RectFromQuadPoints(dict.Get(), 0);
  EXPECT_EQ(4.0f, rect.left);
  EXPECT_EQ(5.0f, rect.bottom);
  EXPECT_EQ(2.0f, rect.right);
  EXPECT_EQ(3.0f, rect.top);
  rect = RectFromQuadPoints(dict.Get(), 1);
  EXPECT_EQ(4.0f, rect.left);
  EXPECT_EQ(3.0f, rect.bottom);
  EXPECT_EQ(6.0f, rect.right);
  EXPECT_EQ(5.0f, rect.top);
  rect = RectFromQuadPoints(dict.Get(), 2);
  EXPECT_EQ(3.0f, rect.left);
  EXPECT_EQ(6.0f, rect.bottom);
  EXPECT_EQ(5.0f, rect.right);
  EXPECT_EQ(7.0f, rect.top);
}

TEST(CPDFAnnotUtilsTest, QuadPointCount) {
  RetainPtr<CPDF_Array> array = CreateQuadPointArrayFromVector({});
  EXPECT_EQ(0u, QuadPointCount(array.Get()));

  for (int i = 0; i < 7; ++i) {
    array->AppendNew<CPDF_Number>(0);
    EXPECT_EQ(0u, QuadPointCount(array.Get()));
  }
  for (int i = 0; i < 8; ++i) {
    array->AppendNew<CPDF_Number>(0);
    EXPECT_EQ(1u, QuadPointCount(array.Get()));
  }
  for (int i = 0; i < 50; ++i) {
    array->AppendNew<CPDF_Number>(0);
  }
  EXPECT_EQ(8u, QuadPointCount(array.Get()));
}

TEST(CPDFAnnotUtilsTest, ValidBorderArray) {
  auto array = pdfium::MakeRetain<CPDF_Array>();
  array->AppendNew<CPDF_Number>(0);
  array->AppendNew<CPDF_Number>(0);
  array->AppendNew<CPDF_Number>(1);
  EXPECT_TRUE(IsValidBorderArray(array.Get()));

  // Float values.
  array->SetNewAt<CPDF_Number>(0, 1.5f);
  array->SetNewAt<CPDF_Number>(1, 2.5f);
  array->SetNewAt<CPDF_Number>(2, 0.5f);
  EXPECT_TRUE(IsValidBorderArray(array.Get()));

  // 4th element is an empty dash array.
  auto dash = array->AppendNew<CPDF_Array>();
  EXPECT_TRUE(IsValidBorderArray(array.Get()));

  // 4th element is a dash array of numbers.
  dash->AppendNew<CPDF_Number>(3);
  dash->AppendNew<CPDF_Number>(2.5f);
  EXPECT_TRUE(IsValidBorderArray(array.Get()));

  // Allow more than 4 elements for future expansion in the spec.
  array->AppendNew<CPDF_String>("future");
  EXPECT_TRUE(IsValidBorderArray(array.Get()));
}

TEST(CPDFAnnotUtilsTest, InvalidBorderArray) {
  EXPECT_FALSE(IsValidBorderArray(nullptr));

  auto array = pdfium::MakeRetain<CPDF_Array>();
  EXPECT_FALSE(IsValidBorderArray(array.Get()));

  // Too few elements.
  array->AppendNew<CPDF_Number>(0);
  EXPECT_FALSE(IsValidBorderArray(array.Get()));
  array->AppendNew<CPDF_Number>(0);
  EXPECT_FALSE(IsValidBorderArray(array.Get()));

  // Non-number in the first 3 elements.
  array->AppendNew<CPDF_Number>(1);
  array->SetNewAt<CPDF_String>(0, "not_a_number");
  EXPECT_FALSE(IsValidBorderArray(array.Get()));
  array->SetNewAt<CPDF_Number>(0, 0);

  array->SetNewAt<CPDF_Name>(1, "not_a_number");
  EXPECT_FALSE(IsValidBorderArray(array.Get()));
  array->SetNewAt<CPDF_Number>(1, 0);

  array->SetNewAt<CPDF_Boolean>(2, true);
  EXPECT_FALSE(IsValidBorderArray(array.Get()));
  array->SetNewAt<CPDF_Number>(2, 1);

  // 4th element is not an array.
  array->AppendNew<CPDF_Number>(3);
  EXPECT_FALSE(IsValidBorderArray(array.Get()));

  // 4th element dash array contains a non-number.
  auto dash = array->SetNewAt<CPDF_Array>(3);
  dash->AppendNew<CPDF_Number>(3);
  dash->AppendNew<CPDF_String>("invalid_dash");
  EXPECT_FALSE(IsValidBorderArray(array.Get()));
}

}  // namespace fpdfdoc
