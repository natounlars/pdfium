// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FPDFDOC_CPDF_ANNOT_UTILS_H_
#define CORE_FPDFDOC_CPDF_ANNOT_UTILS_H_

#include <stddef.h>

#include "core/fpdfdoc/cpdf_annot.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/fx_coordinates.h"

class CPDF_Array;
class CPDF_Dictionary;

namespace fpdfdoc {

CPDF_Annot::Subtype StringToAnnotSubtype(const ByteString& subtype);
ByteString AnnotSubtypeToString(CPDF_Annot::Subtype subtype);
CFX_FloatRect RectFromQuadPointsArray(const CPDF_Array* array, size_t index);
CFX_FloatRect BoundingRectFromQuadPoints(const CPDF_Dictionary* annot_dict);
CFX_FloatRect RectFromQuadPoints(const CPDF_Dictionary* annot_dict,
                                 size_t index);
size_t QuadPointCount(const CPDF_Array* array);

// ISO 32000-1:2008 spec, table 164.
// The array consists of 3 numbers and an optional dash array.
bool IsValidBorderArray(const CPDF_Array* border);

}  // namespace fpdfdoc

#endif  // CORE_FPDFDOC_CPDF_ANNOT_UTILS_H_
