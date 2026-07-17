// Copyright 2020 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fpdfsdk/fpdfxfa/cpdfxfa_context.h"

#include <string>

#include "core/fxcrt/scoped_legacy_embedder_callback.h"
#include "fpdfsdk/cpdfsdk_helpers.h"
#include "public/cpp/fpdf_scopers.h"
#include "public/fpdf_formfill.h"
#include "public/fpdfview.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/utils/path_service.h"
#include "testing/xfa_js_embedder_test.h"
#include "v8/include/v8-locker.h"

class CPDFXFAContextEmbedderTest : public XFAJSEmbedderTest {};

// Should not crash.
TEST_F(CPDFXFAContextEmbedderTest, HasHeap) {
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));

  CPDF_Document* pDocument = CPDFDocumentFromFPDFDocument(document());
  auto* context = static_cast<CPDFXFA_Context*>(pDocument->GetExtension());
  EXPECT_TRUE(context->GetGCHeap());
}

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(CPDFXFAContextEmbedderTest, RejectsWarmLoadFromLegacyCallback) {
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));

  CPDF_Document* pDocument = CPDFDocumentFromFPDFDocument(document());
  auto* context = static_cast<CPDFXFA_Context*>(pDocument->GetExtension());
  ASSERT_EQ(CPDFXFA_Context::LoadStatus::kLoaded, context->GetLoadStatus());

  {
    v8::Unlocker isolate_unlocker(isolate());
    ScopedLegacyEmbedderCallback callback_gate;
    EXPECT_FALSE(FPDF_LoadXFA(document()));
    EXPECT_EQ(static_cast<unsigned long>(FPDF_ERR_XFALOAD),
              FPDF_GetLastError());
  }

  EXPECT_EQ(CPDFXFA_Context::LoadStatus::kLoaded, context->GetLoadStatus());
}

TEST_F(CPDFXFAContextEmbedderTest, RejectsColdLoadFromLegacyCallback) {
  const std::string file_path = PathService::GetTestFilePath("simple_xfa.pdf");
  ScopedFPDFDocument cold_document(
      FPDF_LoadDocument(file_path.c_str(), nullptr));
  ASSERT_TRUE(cold_document);
  ScopedFPDFFormHandle cold_form(SetupFormFillEnvironment(
      cold_document.get(), JavaScriptOption::kEnableJavaScript));
  ASSERT_TRUE(cold_form);

  CPDF_Document* pdf_document =
      CPDFDocumentFromFPDFDocument(cold_document.get());
  auto* context = static_cast<CPDFXFA_Context*>(pdf_document->GetExtension());
  ASSERT_EQ(CPDFXFA_Context::LoadStatus::kPreload, context->GetLoadStatus());

  {
    v8::Unlocker isolate_unlocker(isolate());
    ScopedLegacyEmbedderCallback callback_gate;
    EXPECT_FALSE(FPDF_LoadXFA(cold_document.get()));
    EXPECT_EQ(static_cast<unsigned long>(FPDF_ERR_XFALOAD),
              FPDF_GetLastError());
  }

  EXPECT_EQ(CPDFXFA_Context::LoadStatus::kPreload, context->GetLoadStatus());
  EXPECT_TRUE(FPDF_LoadXFA(cold_document.get()));
}

TEST_F(CPDFXFAContextEmbedderTest,
       RejectsColdLoadWhenLockerPredatesLegacyCallback) {
  const std::string file_path = PathService::GetTestFilePath("simple_xfa.pdf");
  ScopedFPDFDocument cold_document(
      FPDF_LoadDocument(file_path.c_str(), nullptr));
  ASSERT_TRUE(cold_document);
  ScopedFPDFFormHandle cold_form(SetupFormFillEnvironment(
      cold_document.get(), JavaScriptOption::kEnableJavaScript));
  ASSERT_TRUE(cold_form);

  {
    ScopedLegacyEmbedderCallback callback_gate;
    EXPECT_FALSE(FPDF_LoadXFA(cold_document.get()));
    EXPECT_EQ(static_cast<unsigned long>(FPDF_ERR_XFALOAD),
              FPDF_GetLastError());
  }
  EXPECT_TRUE(FPDF_LoadXFA(cold_document.get()));
}
#endif
