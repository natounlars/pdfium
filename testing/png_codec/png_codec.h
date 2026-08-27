// Copyright 2013 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TESTING_PNG_CODEC_PNG_CODEC_H_
#define TESTING_PNG_CODEC_PNG_CODEC_H_

#include <stdint.h>
#include <stdlib.h>  // for size_t.

#include <vector>

#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/span.h"
#include "public/fpdfview.h"

namespace png_codec {

// Decode a PNG into an RGBA pixel array, or BGRA pixel array if
// |reverse_byte_order| is set to true.
std::vector<uint8_t> Decode(pdfium::span<const uint8_t> input,
                            bool reverse_byte_order,
                            int* width,
                            int* height);

// Encode a BGR pixel array into a PNG.
std::vector<uint8_t> EncodeBGR(pdfium::span<const uint8_t> input,
                               int width,
                               int height,
                               int row_byte_width);

// Encode an RGBA pixel array into a PNG.
std::vector<uint8_t> EncodeRGBA(pdfium::span<const uint8_t> input,
                                int width,
                                int height,
                                int row_byte_width);

// Encode an BGRA pixel array into a PNG.
std::vector<uint8_t> EncodeBGRA(pdfium::span<const uint8_t> input,
                                int width,
                                int height,
                                int row_byte_width,
                                bool discard_transparency);

// Encode a grayscale pixel array into a PNG.
std::vector<uint8_t> EncodeGray(pdfium::span<const uint8_t> input,
                                int width,
                                int height,
                                int row_byte_width);

// Convenience encoder for raw buffer with format.
std::vector<uint8_t> Encode(pdfium::span<const uint8_t> input,
                            int width,
                            int height,
                            int stride,
                            int format);

// Convenience encoder for FPDF_BITMAP.
inline std::vector<uint8_t> Encode(FPDF_BITMAP bitmap) {
  const int stride = FPDFBitmap_GetStride(bitmap);
  const int width = FPDFBitmap_GetWidth(bitmap);
  const int height = FPDFBitmap_GetHeight(bitmap);
  CHECK_GE(stride, 0);
  CHECK_GE(width, 0);
  CHECK_GE(height, 0);
  FX_SAFE_FILESIZE size = stride;
  size *= height;
  auto input = UNSAFE_TODO(
      pdfium::span(static_cast<const uint8_t*>(FPDFBitmap_GetBuffer(bitmap)),
                   pdfium::ValueOrDieForType<size_t>(size)));

  return Encode(input, width, height, stride, FPDFBitmap_GetFormat(bitmap));
}

}  // namespace png_codec

#endif  // TESTING_PNG_CODEC_PNG_CODEC_H_
