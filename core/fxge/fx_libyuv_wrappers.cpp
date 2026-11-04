// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/fx_libyuv_wrappers.h"

#include <stddef.h>
#include <stdint.h>

#include "core/fxcrt/check_op.h"
#include "core/fxcrt/fx_2d_size.h"
#include "core/fxcrt/fx_safe_types.h"
#include "third_party/libyuv/include/libyuv/convert_argb.h"
#include "third_party/libyuv/include/libyuv/convert_from_argb.h"
#include "third_party/libyuv/include/libyuv/planar_functions.h"
#include "third_party/libyuv/include/libyuv/rotate.h"
#include "third_party/libyuv/include/libyuv/rotate_argb.h"

namespace pdfium {

namespace {

int GetAbsHeight(int height) {
  FX_SAFE_INT32 safe_height = height;
  int abs_height = safe_height.Abs().ValueOrDie();
  CHECK_GT(abs_height, 0);
  return abs_height;
}

size_t GetRowBytes(int width, int bytes_per_pixel) {
  CHECK_GT(width, 0);
  CHECK_GT(bytes_per_pixel, 0);
  return Fx2DSizeOrDie(width, bytes_per_pixel);
}

size_t GetPlaneBytes(int stride, int width, int rows, int bytes_per_pixel) {
  CHECK_GT(rows, 0);
  const size_t row_bytes = GetRowBytes(width, bytes_per_pixel);
  CHECK_GE(stride, 0);
  CHECK_GE(static_cast<size_t>(stride), row_bytes);
  FX_SAFE_SIZE_T plane_bytes = rows - 1;
  plane_bytes *= stride;
  plane_bytes += row_bytes;
  return plane_bytes.ValueOrDie();
}

}  // namespace

void RGB24ToARGB(pdfium::span<const uint8_t> src_span,
                 int src_stride,
                 pdfium::span<uint8_t> dst_span,
                 int dst_stride,
                 int width,
                 int height) {
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, height, 3));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, width, height, 4));
  int ret = libyuv::RGB24ToARGB(src_span.data(), src_stride, dst_span.data(),
                                dst_stride, width, height);
  CHECK_EQ(ret, 0);
}

void ARGBToRGB24(pdfium::span<const uint8_t> src_span,
                 int src_stride,
                 pdfium::span<uint8_t> dst_span,
                 int dst_stride,
                 int width,
                 int height) {
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, height, 4));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, width, height, 3));
  int ret = libyuv::ARGBToRGB24(src_span.data(), src_stride, dst_span.data(),
                                dst_stride, width, height);
  CHECK_EQ(ret, 0);
}

void ARGBExtractAlpha(pdfium::span<const uint8_t> src_span,
                      int src_stride,
                      pdfium::span<uint8_t> dst_span,
                      int dst_stride,
                      int width,
                      int height) {
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, height, 4));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, width, height, 1));
  int ret = libyuv::ARGBExtractAlpha(
      src_span.data(), src_stride, dst_span.data(), dst_stride, width, height);
  CHECK_EQ(ret, 0);
}

void ARGBCopyYToAlpha(pdfium::span<const uint8_t> src_span,
                      int src_stride,
                      pdfium::span<uint8_t> dst_span,
                      int dst_stride,
                      int width,
                      int height) {
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, height, 1));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, width, height, 4));
  int ret = libyuv::ARGBCopyYToAlpha(
      src_span.data(), src_stride, dst_span.data(), dst_stride, width, height);
  CHECK_EQ(ret, 0);
}

void MirrorPlane(pdfium::span<const uint8_t> src_span,
                 int src_stride,
                 pdfium::span<uint8_t> dst_span,
                 int dst_stride,
                 int width,
                 int height) {
  const int abs_height = GetAbsHeight(height);
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, abs_height, 1));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, width, abs_height, 1));
  libyuv::MirrorPlane(src_span.data(), src_stride, dst_span.data(), dst_stride,
                      width, height);
}

void RGB24Mirror(pdfium::span<const uint8_t> src_span,
                 int src_stride,
                 pdfium::span<uint8_t> dst_span,
                 int dst_stride,
                 int width,
                 int height) {
  const int abs_height = GetAbsHeight(height);
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, abs_height, 3));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, width, abs_height, 3));
  int ret = libyuv::RGB24Mirror(src_span.data(), src_stride, dst_span.data(),
                                dst_stride, width, height);
  CHECK_EQ(ret, 0);
}

void ARGBMirror(pdfium::span<const uint8_t> src_span,
                int src_stride,
                pdfium::span<uint8_t> dst_span,
                int dst_stride,
                int width,
                int height) {
  const int abs_height = GetAbsHeight(height);
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, abs_height, 4));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, width, abs_height, 4));
  int ret = libyuv::ARGBMirror(src_span.data(), src_stride, dst_span.data(),
                               dst_stride, width, height);
  CHECK_EQ(ret, 0);
}

void RotatePlane90(pdfium::span<const uint8_t> src_span,
                   int src_stride,
                   pdfium::span<uint8_t> dst_span,
                   int dst_stride,
                   int width,
                   int height) {
  const int abs_height = GetAbsHeight(height);
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, abs_height, 1));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, abs_height, width, 1));
  int ret = libyuv::RotatePlane(src_span.data(), src_stride, dst_span.data(),
                                dst_stride, width, height, libyuv::kRotate90);
  CHECK_EQ(ret, 0);
}

void RotatePlane270(pdfium::span<const uint8_t> src_span,
                    int src_stride,
                    pdfium::span<uint8_t> dst_span,
                    int dst_stride,
                    int width,
                    int height) {
  const int abs_height = GetAbsHeight(height);
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, abs_height, 1));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, abs_height, width, 1));
  int ret = libyuv::RotatePlane(src_span.data(), src_stride, dst_span.data(),
                                dst_stride, width, height, libyuv::kRotate270);
  CHECK_EQ(ret, 0);
}

void TransposePlane(pdfium::span<const uint8_t> src_span,
                    int src_stride,
                    pdfium::span<uint8_t> dst_span,
                    int dst_stride,
                    int width,
                    int height) {
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, height, 1));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, height, width, 1));
  libyuv::TransposePlane(src_span.data(), src_stride, dst_span.data(),
                         dst_stride, width, height);
}

bool ARGBRotate90(pdfium::span<const uint8_t> src_span,
                  int src_stride,
                  pdfium::span<uint8_t> dst_span,
                  int dst_stride,
                  int width,
                  int height) {
  const int abs_height = GetAbsHeight(height);
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, abs_height, 4));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, abs_height, width, 4));
  return libyuv::ARGBRotate(src_span.data(), src_stride, dst_span.data(),
                            dst_stride, width, height, libyuv::kRotate90) == 0;
}

bool ARGBRotate270(pdfium::span<const uint8_t> src_span,
                   int src_stride,
                   pdfium::span<uint8_t> dst_span,
                   int dst_stride,
                   int width,
                   int height) {
  const int abs_height = GetAbsHeight(height);
  CHECK_GE(src_span.size(), GetPlaneBytes(src_stride, width, abs_height, 4));
  CHECK_GE(dst_span.size(), GetPlaneBytes(dst_stride, abs_height, width, 4));
  return libyuv::ARGBRotate(src_span.data(), src_stride, dst_span.data(),
                            dst_stride, width, height, libyuv::kRotate270) == 0;
}

void RGB24ToRAWRow(pdfium::span<const uint8_t> src_span,
                   pdfium::span<uint8_t> dst_span,
                   int width) {
  CHECK_GE(src_span.size(), GetRowBytes(width, 3));
  CHECK_GE(dst_span.size(), GetRowBytes(width, 3));
  int ret =
      libyuv::RGB24ToRAW(src_span.data(), 0, dst_span.data(), 0, width, 1);
  CHECK_EQ(ret, 0);
}

void RGB24ToARGBRow(pdfium::span<const uint8_t> src_span,
                    pdfium::span<uint8_t> dst_span,
                    int width) {
  CHECK_GE(src_span.size(), GetRowBytes(width, 3));
  CHECK_GE(dst_span.size(), GetRowBytes(width, 4));
  int ret =
      libyuv::RGB24ToARGB(src_span.data(), 0, dst_span.data(), 0, width, 1);
  CHECK_EQ(ret, 0);
}

void RAWToARGBRow(pdfium::span<const uint8_t> src_span,
                  pdfium::span<uint8_t> dst_span,
                  int width) {
  CHECK_GE(src_span.size(), GetRowBytes(width, 3));
  CHECK_GE(dst_span.size(), GetRowBytes(width, 4));
  int ret = libyuv::RAWToARGB(src_span.data(), 0, dst_span.data(), 0, width, 1);
  CHECK_EQ(ret, 0);
}

void ARGBToRGB24Row(pdfium::span<const uint8_t> src_span,
                    pdfium::span<uint8_t> dst_span,
                    int width) {
  CHECK_GE(src_span.size(), GetRowBytes(width, 4));
  CHECK_GE(dst_span.size(), GetRowBytes(width, 3));
  int ret =
      libyuv::ARGBToRGB24(src_span.data(), 0, dst_span.data(), 0, width, 1);
  CHECK_EQ(ret, 0);
}

void ARGBExtractAlphaRow(pdfium::span<const uint8_t> src_span,
                         pdfium::span<uint8_t> dst_span,
                         int width) {
  CHECK_GE(src_span.size(), GetRowBytes(width, 4));
  CHECK_GE(dst_span.size(), GetRowBytes(width, 1));
  int ret = libyuv::ARGBExtractAlpha(src_span.data(), 0, dst_span.data(), 0,
                                     width, 1);
  CHECK_EQ(ret, 0);
}

void MirrorPlaneRow(pdfium::span<const uint8_t> src_span,
                    pdfium::span<uint8_t> dst_span,
                    int width) {
  CHECK_GE(src_span.size(), GetRowBytes(width, 1));
  CHECK_GE(dst_span.size(), GetRowBytes(width, 1));
  libyuv::MirrorPlane(src_span.data(), 0, dst_span.data(), 0, width, 1);
}

void RGB24MirrorRow(pdfium::span<const uint8_t> src_span,
                    pdfium::span<uint8_t> dst_span,
                    int width) {
  CHECK_GE(src_span.size(), GetRowBytes(width, 3));
  CHECK_GE(dst_span.size(), GetRowBytes(width, 3));
  int ret =
      libyuv::RGB24Mirror(src_span.data(), 0, dst_span.data(), 0, width, 1);
  CHECK_EQ(ret, 0);
}

void ARGBMirrorRow(pdfium::span<const uint8_t> src_span,
                   pdfium::span<uint8_t> dst_span,
                   int width) {
  CHECK_GE(src_span.size(), GetRowBytes(width, 4));
  CHECK_GE(dst_span.size(), GetRowBytes(width, 4));
  int ret =
      libyuv::ARGBMirror(src_span.data(), 0, dst_span.data(), 0, width, 1);
  CHECK_EQ(ret, 0);
}

}  // namespace pdfium
