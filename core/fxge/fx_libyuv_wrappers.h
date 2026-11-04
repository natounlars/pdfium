// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXGE_FX_LIBYUV_WRAPPERS_H_
#define CORE_FXGE_FX_LIBYUV_WRAPPERS_H_

#if !defined(PDF_USE_LIBYUV)
#error "PDF_USE_LIBYUV must be defined."
#endif

#include <stdint.h>

#include "core/fxcrt/span.h"

namespace pdfium {

// Span-based wrappers around functions in third_party/libyuv/include/libyuv/.
// See the corresponding libyuv headers for detailed documentation.

// 2D plane operations.
void RGB24ToARGB(pdfium::span<const uint8_t> src_span,
                 int src_stride,
                 pdfium::span<uint8_t> dst_span,
                 int dst_stride,
                 int width,
                 int height);

void ARGBToRGB24(pdfium::span<const uint8_t> src_span,
                 int src_stride,
                 pdfium::span<uint8_t> dst_span,
                 int dst_stride,
                 int width,
                 int height);

void ARGBExtractAlpha(pdfium::span<const uint8_t> src_span,
                      int src_stride,
                      pdfium::span<uint8_t> dst_span,
                      int dst_stride,
                      int width,
                      int height);

void ARGBCopyYToAlpha(pdfium::span<const uint8_t> src_span,
                      int src_stride,
                      pdfium::span<uint8_t> dst_span,
                      int dst_stride,
                      int width,
                      int height);

// For mirror and rotate functions below, negative `height` inverts the image
// vertically.
void MirrorPlane(pdfium::span<const uint8_t> src_span,
                 int src_stride,
                 pdfium::span<uint8_t> dst_span,
                 int dst_stride,
                 int width,
                 int height);

void RGB24Mirror(pdfium::span<const uint8_t> src_span,
                 int src_stride,
                 pdfium::span<uint8_t> dst_span,
                 int dst_stride,
                 int width,
                 int height);

void ARGBMirror(pdfium::span<const uint8_t> src_span,
                int src_stride,
                pdfium::span<uint8_t> dst_span,
                int dst_stride,
                int width,
                int height);

void RotatePlane90(pdfium::span<const uint8_t> src_span,
                   int src_stride,
                   pdfium::span<uint8_t> dst_span,
                   int dst_stride,
                   int width,
                   int height);

void RotatePlane270(pdfium::span<const uint8_t> src_span,
                    int src_stride,
                    pdfium::span<uint8_t> dst_span,
                    int dst_stride,
                    int width,
                    int height);

void TransposePlane(pdfium::span<const uint8_t> src_span,
                    int src_stride,
                    pdfium::span<uint8_t> dst_span,
                    int dst_stride,
                    int width,
                    int height);

bool ARGBRotate90(pdfium::span<const uint8_t> src_span,
                  int src_stride,
                  pdfium::span<uint8_t> dst_span,
                  int dst_stride,
                  int width,
                  int height);

bool ARGBRotate270(pdfium::span<const uint8_t> src_span,
                   int src_stride,
                   pdfium::span<uint8_t> dst_span,
                   int dst_stride,
                   int width,
                   int height);

// Single-row operations.
void RGB24ToRAWRow(pdfium::span<const uint8_t> src_span,
                   pdfium::span<uint8_t> dst_span,
                   int width);

void RGB24ToARGBRow(pdfium::span<const uint8_t> src_span,
                    pdfium::span<uint8_t> dst_span,
                    int width);

void RAWToARGBRow(pdfium::span<const uint8_t> src_span,
                  pdfium::span<uint8_t> dst_span,
                  int width);

void ARGBToRGB24Row(pdfium::span<const uint8_t> src_span,
                    pdfium::span<uint8_t> dst_span,
                    int width);

void ARGBExtractAlphaRow(pdfium::span<const uint8_t> src_span,
                         pdfium::span<uint8_t> dst_span,
                         int width);

void MirrorPlaneRow(pdfium::span<const uint8_t> src_span,
                    pdfium::span<uint8_t> dst_span,
                    int width);

void RGB24MirrorRow(pdfium::span<const uint8_t> src_span,
                    pdfium::span<uint8_t> dst_span,
                    int width);

void ARGBMirrorRow(pdfium::span<const uint8_t> src_span,
                   pdfium::span<uint8_t> dst_span,
                   int width);

}  // namespace pdfium

#endif  // CORE_FXGE_FX_LIBYUV_WRAPPERS_H_
