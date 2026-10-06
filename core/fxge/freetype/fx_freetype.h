// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXGE_FREETYPE_FX_FREETYPE_H_
#define CORE_FXGE_FREETYPE_FX_FREETYPE_H_

#if !defined(PDF_ENABLE_FREETYPE)
#error "PDF_ENABLE_FREETYPE must be defined."
#endif  // defined(PDF_ENABLE_FREETYPE)

#include <memory>

#include "core/fxcrt/span.h"

using FT_Long = signed long;
using FT_Pos = signed long;

using FT_FaceRec = struct FT_FaceRec_;
using FXFT_LibraryRec = struct FT_LibraryRec_;
using FT_MM_Var = struct FT_MM_Var_;
using FT_Var_Axis = struct FT_Var_Axis_;
using FT_CharMap = struct FT_CharMapRec_*;

struct FXFTFaceRecDeleter {
  void operator()(FT_FaceRec* pRec);
};

struct FXFTLibraryRecDeleter {
  void operator()(FXFT_LibraryRec* pRec);
};

struct FXFTMMVarDeleter {
  void operator()(FT_MM_Var* variation_desc);
};

using ScopedFXFTFaceRec = std::unique_ptr<FT_FaceRec, FXFTFaceRecDeleter>;
using ScopedFXFTLibraryRec =
    std::unique_ptr<FXFT_LibraryRec, FXFTLibraryRecDeleter>;

class ScopedFXFTMMVar {
 public:
  explicit ScopedFXFTMMVar(FT_FaceRec* face);
  ~ScopedFXFTMMVar();

  explicit operator bool() const { return !!variation_desc_; }

  FT_Pos GetAxisDefault(size_t index) const;
  FT_Long GetAxisMin(size_t index) const;
  FT_Long GetAxisMax(size_t index) const;

 private:
  std::unique_ptr<FT_MM_Var, FXFTMMVarDeleter> const variation_desc_;
  // Points into `variation_desc_`.
  const pdfium::span<const FT_Var_Axis> axis_;
};

ScopedFXFTLibraryRec InitializeFreeType();
bool FreeTypeSetLcdFilterMode(FXFT_LibraryRec* ft_library);
bool FreeTypeVersionSupportsHinting(FXFT_LibraryRec* ft_library);

int FXFT_unicode_from_adobe_name(const char* glyph_name);
void FXFT_adobe_name_from_unicode(pdfium::span<char> name_buf, wchar_t unicode);

#endif  // CORE_FXGE_FREETYPE_FX_FREETYPE_H_
