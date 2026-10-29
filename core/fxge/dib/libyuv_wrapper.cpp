// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/dib/libyuv_wrapper.h"

#include "core/fxcrt/check_op.h"
#include "core/fxcrt/numerics/safe_conversions.h"
#include "third_party/libyuv/include/libyuv/convert_argb.h"
#include "third_party/libyuv/include/libyuv/convert_from_argb.h"
#include "third_party/libyuv/include/libyuv/planar_functions.h"

// Avoid macro conflict with `fxge::RGB24ToRAW()`.
#undef RGB24ToRAW

namespace fxge {

void ARGBExtractAlpha(pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src_span,
                      pdfium::span<uint8_t> dst_span) {
  CHECK_EQ(src_span.size(), dst_span.size());
  libyuv::ARGBExtractAlpha(pdfium::as_bytes(src_span).data(), 0,
                           dst_span.data(), 0,
                           pdfium::checked_cast<int>(src_span.size()), 1);
}

void ARGBMirror(pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src_span,
                pdfium::span<FX_BGRA_STRUCT<uint8_t>> dst_span) {
  CHECK_EQ(src_span.size(), dst_span.size());
  libyuv::ARGBMirror(pdfium::as_bytes(src_span).data(), 0,
                     pdfium::as_writable_bytes(dst_span).data(), 0,
                     pdfium::checked_cast<int>(src_span.size()), 1);
}

void ARGBToRGB24(pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src_span,
                 pdfium::span<FX_BGR_STRUCT<uint8_t>> dst_span) {
  CHECK_EQ(src_span.size(), dst_span.size());
  libyuv::ARGBToRGB24(pdfium::as_bytes(src_span).data(), 0,
                      pdfium::as_writable_bytes(dst_span).data(), 0,
                      pdfium::checked_cast<int>(src_span.size()), 1);
}

void MirrorPlane(pdfium::span<const uint8_t> src_span,
                 pdfium::span<uint8_t> dst_span) {
  CHECK_EQ(src_span.size(), dst_span.size());
  libyuv::MirrorPlane(src_span.data(), 0, dst_span.data(), 0,
                      pdfium::checked_cast<int>(src_span.size()), 1);
}

void RAWToARGB(pdfium::span<const FX_BGR_STRUCT<uint8_t>> src_span,
               pdfium::span<FX_RGBA_STRUCT<uint8_t>> dst_span) {
  CHECK_EQ(src_span.size(), dst_span.size());
  libyuv::RAWToARGB(pdfium::as_bytes(src_span).data(), 0,
                    pdfium::as_writable_bytes(dst_span).data(), 0,
                    pdfium::checked_cast<int>(src_span.size()), 1);
}

void RGB24Mirror(pdfium::span<const FX_BGR_STRUCT<uint8_t>> src_span,
                 pdfium::span<FX_BGR_STRUCT<uint8_t>> dst_span) {
  CHECK_EQ(src_span.size(), dst_span.size());
  libyuv::RGB24Mirror(pdfium::as_bytes(src_span).data(), 0,
                      pdfium::as_writable_bytes(dst_span).data(), 0,
                      pdfium::checked_cast<int>(src_span.size()), 1);
}

void RGB24ToARGB(pdfium::span<const FX_BGR_STRUCT<uint8_t>> src_span,
                 pdfium::span<FX_BGRA_STRUCT<uint8_t>> dst_span) {
  CHECK_EQ(src_span.size(), dst_span.size());
  libyuv::RGB24ToARGB(pdfium::as_bytes(src_span).data(), 0,
                      pdfium::as_writable_bytes(dst_span).data(), 0,
                      pdfium::checked_cast<int>(src_span.size()), 1);
}

void RGB24ToRAW(pdfium::span<const FX_RGB_STRUCT<uint8_t>> src_span,
                pdfium::span<FX_RGB_STRUCT<uint8_t>> dst_span) {
  CHECK_EQ(src_span.size(), dst_span.size());
  libyuv::RAWToRGB24(pdfium::as_bytes(src_span).data(), 0,
                     pdfium::as_writable_bytes(dst_span).data(), 0,
                     pdfium::checked_cast<int>(src_span.size()), 1);
}

}  // namespace fxge
