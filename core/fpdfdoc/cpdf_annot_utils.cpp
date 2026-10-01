// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfdoc/cpdf_annot_utils.h"

#include "core/fpdfapi/parser/cpdf_array.h"
#include "core/fpdfapi/parser/cpdf_number.h"
#include "core/fxcrt/retain_ptr.h"

namespace fpdfdoc {

bool IsValidBorderArray(const CPDF_Array* border) {
  if (!border || border->size() < 3) {
    return false;
  }
  for (size_t i = 0; i < 3; ++i) {
    if (!border->GetNumberAt(i)) {
      return false;
    }
  }
  if (border->size() >= 4) {
    RetainPtr<const CPDF_Array> dash = border->GetArrayAt(3);
    if (!dash) {
      return false;
    }
    for (size_t i = 0; i < dash->size(); ++i) {
      if (!dash->GetNumberAt(i)) {
        return false;
      }
    }
  }
  return true;
}

}  // namespace fpdfdoc
