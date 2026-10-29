// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXGE_DIB_LIBYUV_WRAPPER_H_
#define CORE_FXGE_DIB_LIBYUV_WRAPPER_H_

#if !defined(PDF_USE_LIBYUV)
#error "PDF_USE_LIBYUV must be defined."
#endif

#include <stdint.h>

#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"

namespace fxge {

void ARGBExtractAlpha(pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src_span,
                      pdfium::span<uint8_t> dst_span);
void ARGBMirror(pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src_span,
                pdfium::span<FX_BGRA_STRUCT<uint8_t>> dst_span);
void ARGBToRGB24(pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src_span,
                 pdfium::span<FX_BGR_STRUCT<uint8_t>> dst_span);
void MirrorPlane(pdfium::span<const uint8_t> src_span,
                 pdfium::span<uint8_t> dst_span);
void RAWToARGB(pdfium::span<const FX_BGR_STRUCT<uint8_t>> src_span,
               pdfium::span<FX_RGBA_STRUCT<uint8_t>> dst_span);
void RGB24Mirror(pdfium::span<const FX_BGR_STRUCT<uint8_t>> src_span,
                 pdfium::span<FX_BGR_STRUCT<uint8_t>> dst_span);
void RGB24ToARGB(pdfium::span<const FX_BGR_STRUCT<uint8_t>> src_span,
                 pdfium::span<FX_BGRA_STRUCT<uint8_t>> dst_span);
void RGB24ToRAW(pdfium::span<const FX_RGB_STRUCT<uint8_t>> src_span,
                pdfium::span<FX_RGB_STRUCT<uint8_t>> dst_span);

}  // namespace fxge

#endif  // CORE_FXGE_DIB_LIBYUV_WRAPPER_H_
