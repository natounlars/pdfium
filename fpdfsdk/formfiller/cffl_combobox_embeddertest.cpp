// Copyright 2022 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fpdfsdk/formfiller/cffl_combobox.h"

#include "core/fpdfdoc/cpdf_formfield.h"
#include "core/fxcrt/cfx_bidi_resolver.h"
#include "fpdfsdk/cpdfsdk_widget.h"
#include "fpdfsdk/pwl/cpwl_combo_box.h"
#include "fpdfsdk/pwl/cpwl_combo_box_embeddertest.h"
#include "fpdfsdk/pwl/cpwl_edit.h"
#include "testing/gtest/include/gtest/gtest.h"

class CFFLComboBoxEmbedderTest : public CPWLComboBoxEmbedderTest {};

TEST_F(CFFLComboBoxEmbedderTest, GetActionData) {
  ScopedPage page = CreateAndInitializeFormComboboxPDF();
  ASSERT_TRUE(page);
  FormFillerAndWindowSetup(GetCPDFSDKAnnotNormal());
  {
    CFFL_FieldAction result;
    GetCFFLFormField()->GetActionData(GetPageView(), CPDF_AAction::kKeyStroke,
                                      result);
    EXPECT_EQ(L"Banana", result.sValue);
    EXPECT_EQ(L"Banana", result.sChangeEx);
  }
  {
    CFFL_FieldAction result;
    GetCFFLFormField()->GetActionData(GetPageView(), CPDF_AAction::kValidate,
                                      result);
    EXPECT_EQ(L"Banana", result.sValue);
    EXPECT_EQ(L"", result.sChangeEx);
  }
  {
    CFFL_FieldAction result;
    GetCFFLFormField()->GetActionData(GetPageView(), CPDF_AAction::kGetFocus,
                                      result);
    EXPECT_EQ(L"Banana", result.sValue);
    EXPECT_EQ(L"", result.sChangeEx);
  }
}

TEST_F(CFFLComboBoxEmbedderTest, SetActionData) {
  ScopedPage page = CreateAndInitializeFormComboboxPDF();
  ASSERT_TRUE(page);
  FormFillerAndWindowSetup(GetCPDFSDKAnnotNormal());
  CFFL_FieldAction input_fa;
  input_fa.nSelStart = 2;
  input_fa.nSelEnd = 4;
  input_fa.sChange = L"Hamster";
  GetCFFLFormField()->SetActionData(GetPageView(), CPDF_AAction::kKeyStroke,
                                    input_fa);

  CFFL_FieldAction output_fa;
  GetCFFLFormField()->GetActionData(GetPageView(), CPDF_AAction::kKeyStroke,
                                    output_fa);
  EXPECT_EQ(L"BaHamsterna", output_fa.sValue);
}

TEST_F(CFFLComboBoxEmbedderTest, TextDirectionPassedToPWLComboBox) {
  ScopedPage page = CreateAndInitializeFormComboboxPDF();
  ASSERT_TRUE(page);

  CPDFSDK_Widget* annot = GetCPDFSDKAnnotNormal();
  CPDF_FormField* form_field = annot->GetFormField();

  form_field->SetSessionTextDirection(
      CFX_BidiResolver::ParagraphDirection::kRightToLeft);

  FormFillerAndWindowSetup(annot);
  CPWL_ComboBox* combo_box = GetCPWLComboBox();
  // TODO(crbug.com/537870008): This asserts the legacy buggy behavior to
  // explicitly document the failure mode. The correct behavior should
  // pass down the session text direction to the PWL Edit, resulting in
  // kRightToLeft.
  EXPECT_EQ(CFX_BidiResolver::ParagraphDirection::kAuto,
            combo_box->GetEdit()->GetTextDirection());
}
