// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FPDFDOC_CPDF_ANNOT_UTILS_H_
#define CORE_FPDFDOC_CPDF_ANNOT_UTILS_H_

class CPDF_Array;

namespace fpdfdoc {

// ISO 32000-1:2008 spec, table 164.
// The array consists of 3 numbers and an optional dash array.
bool IsValidBorderArray(const CPDF_Array* border);

}  // namespace fpdfdoc

#endif  // CORE_FPDFDOC_CPDF_ANNOT_UTILS_H_
