// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXGE_AGG_CFX_AGG_CLIPRGN_HWY_H_
#define CORE_FXGE_AGG_CFX_AGG_CLIPRGN_HWY_H_

#include <stdint.h>

#include "core/fxcrt/span.h"

namespace pdfium {

// Blends opaque white into a gray mask using AGG's coverage arithmetic.
// Unlike AlphaMerge(), this divides by 256 and copies white at coverage 255.
void BlendClipMaskSpanSimd(pdfium::span<const uint8_t> covers,
                           pdfium::span<uint8_t> dest);

}  // namespace pdfium

#endif  // CORE_FXGE_AGG_CFX_AGG_CLIPRGN_HWY_H_
