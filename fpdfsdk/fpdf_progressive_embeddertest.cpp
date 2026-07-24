// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/page/cpdf_page.h"
#include "core/fxge/cfx_gemodule.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "fpdfsdk/cpdfsdk_helpers.h"
#include "public/cpp/fpdf_scopers.h"
#include "public/fpdf_progressive.h"
#include "testing/embedder_test.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

#if defined(PDF_USE_SKIA)
FPDF_BOOL NeverPause(IFSDK_PAUSE*) {
  return false;
}
#endif

}  // namespace

class FPDFProgressiveEmbedderTest : public EmbedderTest {};

TEST_F(FPDFProgressiveEmbedderTest,
       BitmapAllocationFailureLeavesNoRenderContext) {
#if !defined(PDF_USE_SKIA)
  GTEST_SKIP() << "Requires the Skia renderer";
#else
  if (!CFX_GEModule::Get()->UseSkiaRenderer()) {
    GTEST_SKIP() << "Requires the Skia renderer";
  }

  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  static constexpr int kWidth = 1;
  static constexpr int kHeight = 1;
  // Skia converts 24-bpp BGR input to an internal `kBgraPremul` bitmap when
  // creating the render device. Target that backing-bitmap allocation below.
  ScopedFPDFBitmap bitmap(FPDFBitmap_CreateEx(
      kWidth, kHeight, FPDFBitmap_BGR, /*first_scan=*/nullptr, /*stride=*/0));
  ASSERT_TRUE(bitmap);
  ASSERT_EQ(FPDFBitmap_BGR, FPDFBitmap_GetFormat(bitmap.get()));

  CPDF_Page* cpdf_page = CPDFPageFromFPDFPage(page.get());
  ASSERT_TRUE(cpdf_page);
  ASSERT_FALSE(cpdf_page->GetRenderContext());

  IFSDK_PAUSE pause = {};
  pause.version = 1;
  pause.NeedToPauseNow = NeverPause;

  {
    CFX_DIBitmap::ScopedFailNextCreateForTesting fail_next_create(
        FXDIB_Format::kBgraPremul);
    EXPECT_EQ(FPDF_RENDER_FAILED,
              FPDF_RenderPageBitmap_Start(bitmap.get(), page.get(), 0, 0,
                                          kWidth, kHeight, 0, 0, &pause));
    EXPECT_TRUE(fail_next_create.WasTriggered());
  }
  EXPECT_FALSE(cpdf_page->GetRenderContext());
  FPDF_RenderPage_Close(page.get());
#endif  // defined(PDF_USE_SKIA)
}
