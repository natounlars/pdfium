// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/cfx_face.h"

#include <memory>

#include "core/fxcrt/cfx_read_only_span_stream.h"
#include "core/fxge/cfx_gemodule.h"
#include "core/fxge/cfx_glyphbitmap.h"
#include "core/fxge/cfx_path.h"
#include "core/fxge/cfx_substfont.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/fontdata/chromefontdata/chromefontdata.h"
#include "core/fxge/fx_font.h"
#include "core/fxge/fx_fontencoding.h"
#include "testing/gtest/include/gtest/gtest.h"

#if defined(PDF_ENABLE_FONTATIONS)
TEST(CFXFaceTest, BuiltInGenericFontScaling) {
  if (!CFX_GEModule::IsFontations()) {
    GTEST_SKIP() << "Not a fontations-based renderer";
  }

  auto stream =
      pdfium::MakeRetain<CFX_ReadOnlySpanStream>(kFoxitSansMMFontData);
  auto face = CFX_Face::New(nullptr, stream, 0);
  ASSERT_TRUE(face);

  CFX_SubstFont subst_font;
  subst_font.SetIsBuiltInGenericFont();

  EXPECT_TRUE(face->SelectCharMap(fxge::FontEncoding::kAdobeCustom));
  int gid_x = face->GetCharIndex(120);
  ASSERT_EQ(gid_x, 103);

  int unscaled_width = face->GetGlyphWidth(gid_x, /*dest_width=*/0,
                                           /*weight=*/0, &subst_font);
  EXPECT_EQ(unscaled_width, 530);

  constexpr int kTargetDestWidth = 700;
  int scaled_width = face->GetGlyphWidth(gid_x, kTargetDestWidth,
                                         /*weight=*/0, &subst_font);
  EXPECT_NEAR(scaled_width, kTargetDestWidth, 1);

  auto unscaled_path = face->LoadGlyphPath(gid_x, /*dest_width=*/0,
                                           /*is_vertical=*/false, &subst_font);
  ASSERT_TRUE(unscaled_path);

  auto scaled_path = face->LoadGlyphPath(gid_x, kTargetDestWidth,
                                         /*is_vertical=*/false, &subst_font);
  ASSERT_TRUE(scaled_path);

  float unscaled_path_width = unscaled_path->GetBoundingBox().Width();
  float scaled_path_width = scaled_path->GetBoundingBox().Width();
  EXPECT_GT(scaled_path_width, unscaled_path_width);

#if defined(PDF_ENABLE_FREETYPE)
  constexpr CFX_Matrix kMatrix(12.0f, 0, 0, 12.0f, 0, 0);
  auto unscaled_bitmap = face->RenderGlyph(
      gid_x, /*is_cid_font=*/false, /*is_vertical=*/false, kMatrix,
      /*dest_width=*/0, FontAntiAliasingMode::kNormal, &subst_font);
  ASSERT_TRUE(unscaled_bitmap);
  ASSERT_TRUE(unscaled_bitmap->GetBitmap());

  auto scaled_bitmap = face->RenderGlyph(
      gid_x, /*is_cid_font=*/false, /*is_vertical=*/false, kMatrix,
      kTargetDestWidth, FontAntiAliasingMode::kNormal, &subst_font);
  ASSERT_TRUE(scaled_bitmap);
  ASSERT_TRUE(scaled_bitmap->GetBitmap());

  EXPECT_GT(scaled_bitmap->GetBitmap()->GetWidth(),
            unscaled_bitmap->GetBitmap()->GetWidth());
#endif  // defined(PDF_ENABLE_FREETYPE)
}
#endif  // defined(PDF_ENABLE_FONTATIONS)
