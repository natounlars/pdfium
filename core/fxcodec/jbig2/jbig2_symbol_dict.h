// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_JBIG2_JBIG2_SYMBOL_DICT_H_
#define CORE_FXCODEC_JBIG2_JBIG2_SYMBOL_DICT_H_

#include <memory>
#include <utility>
#include <vector>

#include "core/fxcodec/jbig2/jbig2_arith_decoder.h"
#include "core/fxcrt/retain_ptr.h"

class CJBig2_Image;

// A symbol's bitmap. A symbol dictionary can export symbols of the
// dictionaries it refers to. Symbols are not modified once decoded, so such
// dictionaries share them instead of each holding a copy.
class CJBig2_Symbol final : public Retainable {
 public:
  CONSTRUCT_VIA_MAKE_RETAIN;

  CJBig2_Image* image() const { return image_.get(); }

 private:
  explicit CJBig2_Symbol(std::unique_ptr<CJBig2_Image> image);
  ~CJBig2_Symbol() override;

  const std::unique_ptr<CJBig2_Image> image_;
};

class CJBig2_SymbolDict {
 public:
  CJBig2_SymbolDict();
  ~CJBig2_SymbolDict();

  // Adds a newly decoded symbol. `image` is null for a symbol without a
  // bitmap.
  void AddImage(std::unique_ptr<CJBig2_Image> image);
  // Adds a symbol of another dictionary, as GetSymbol() returns it.
  void AddSymbol(RetainPtr<CJBig2_Symbol> symbol);

  size_t NumImages() const { return sdexsyms_.size(); }
  CJBig2_Image* GetImage(size_t index) const {
    const RetainPtr<CJBig2_Symbol>& symbol = sdexsyms_[index];
    return symbol ? symbol->image() : nullptr;
  }
  // Null for a symbol without a bitmap.
  const RetainPtr<CJBig2_Symbol>& GetSymbol(size_t index) const {
    return sdexsyms_[index];
  }

  const std::vector<JBig2ArithCtx>& GbContexts() const { return gb_contexts_; }
  const std::vector<JBig2ArithCtx>& GrContexts() const { return gr_contexts_; }

  void SetGbContexts(std::vector<JBig2ArithCtx> gbContexts) {
    gb_contexts_ = std::move(gbContexts);
  }
  void SetGrContexts(std::vector<JBig2ArithCtx> grContexts) {
    gr_contexts_ = std::move(grContexts);
  }

 private:
  std::vector<JBig2ArithCtx> gb_contexts_;
  std::vector<JBig2ArithCtx> gr_contexts_;
  std::vector<RetainPtr<CJBig2_Symbol>> sdexsyms_;
};

#endif  // CORE_FXCODEC_JBIG2_JBIG2_SYMBOL_DICT_H_
