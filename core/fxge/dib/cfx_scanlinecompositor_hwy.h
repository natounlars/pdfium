// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXGE_DIB_CFX_SCANLINECOMPOSITOR_HWY_H_
#define CORE_FXGE_DIB_CFX_SCANLINECOMPOSITOR_HWY_H_

#include <stdint.h>

#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"

// Highway kernels for the scanline-compositor cases, each bit-exact with
// the scalar reference it replaces. Runtime target selection is internal.

// Porter-Duff "over": packed BGRA, normal blend, no clip. Per pixel:
//   back.a == 0   -> copy src        src.a == 255 -> copy src (opaque)
//   src.a  == 0   -> keep dest       else dest = AlphaMerge/AlphaUnion over
// `src` and `dest` must have equal length.
void CompositeRowBgra2BgraSimd(
    pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src_span,
    pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest_span);

// Opaque BGRA(4) -> BGRA copy with alpha forced 0xFF (src alpha ignored).
// src and dest must be packed BGRA of equal length.
void CompositeRowBgra2BgrxForceOpaqueSimd(
    pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src_span,
    pdfium::span<FX_BGRA_STRUCT<uint8_t>> dest_span);

#endif  // CORE_FXGE_DIB_CFX_SCANLINECOMPOSITOR_HWY_H_
