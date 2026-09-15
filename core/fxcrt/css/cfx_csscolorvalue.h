// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCRT_CSS_CFX_CSSCOLORVALUE_H_
#define CORE_FXCRT_CSS_CFX_CSSCOLORVALUE_H_

#include <stdint.h>

#include "core/fxcrt/css/cfx_cssvalue.h"

class CFX_CSSColorValue final : public CFX_CSSValue {
 public:
  explicit CFX_CSSColorValue(CFX_CSSColor color);
  ~CFX_CSSColorValue() override;

  CFX_CSSColor Value() const { return value_; }

 private:
  CFX_CSSColor value_;
};

#endif  // CORE_FXCRT_CSS_CFX_CSSCOLORVALUE_H_
