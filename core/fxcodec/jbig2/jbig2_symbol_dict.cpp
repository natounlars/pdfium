// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/jbig2/jbig2_symbol_dict.h"

#include "core/fxcodec/jbig2/jbig2_image.h"

CJBig2_Symbol::CJBig2_Symbol(std::unique_ptr<CJBig2_Image> image)
    : image_(std::move(image)) {}

CJBig2_Symbol::~CJBig2_Symbol() = default;

CJBig2_SymbolDict::CJBig2_SymbolDict() = default;

CJBig2_SymbolDict::~CJBig2_SymbolDict() = default;

void CJBig2_SymbolDict::AddImage(std::unique_ptr<CJBig2_Image> image) {
  sdexsyms_.push_back(
      image ? pdfium::MakeRetain<CJBig2_Symbol>(std::move(image)) : nullptr);
}

void CJBig2_SymbolDict::AddSymbol(RetainPtr<CJBig2_Symbol> symbol) {
  sdexsyms_.push_back(std::move(symbol));
}
