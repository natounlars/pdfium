// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXGE_AGG_CFX_AGG_DEVICEDRIVER_HWY_H_
#define CORE_FXGE_AGG_CFX_AGG_DEVICEDRIVER_HWY_H_

#include <stdint.h>

#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"

// SIMD replacement for `CFX_AggRenderer::CompositeSpanARGB()` with one
// coverage source. `color` in `dest_span` byte order. Empty `cover_span`: full
// cover.
void CompositeSpanARGBSimd(FX_BGRA_STRUCT<uint8_t> color,
                           pdfium::span<const uint8_t> cover_span,
                           pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest_span);

#endif  // CORE_FXGE_AGG_CFX_AGG_DEVICEDRIVER_HWY_H_
