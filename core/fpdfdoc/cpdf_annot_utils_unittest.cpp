// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfdoc/cpdf_annot_utils.h"

#include "core/fpdfapi/parser/cpdf_array.h"
#include "core/fpdfapi/parser/cpdf_boolean.h"
#include "core/fpdfapi/parser/cpdf_name.h"
#include "core/fpdfapi/parser/cpdf_number.h"
#include "core/fpdfapi/parser/cpdf_string.h"
#include "core/fxcrt/retain_ptr.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace fpdfdoc {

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
