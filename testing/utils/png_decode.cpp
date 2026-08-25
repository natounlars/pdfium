// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/utils/png_decode.h"

#include <stdint.h>

#include <vector>

#include "core/fxcrt/span.h"
#include "testing/image_diff/image_diff_png.h"

std::vector<uint8_t> DecodePng(pdfium::span<const uint8_t> input,
                               bool reverse_byte_order,
                               int* width,
                               int* height) {
  return image_diff_png::DecodePNG(input, reverse_byte_order, width, height);
}
