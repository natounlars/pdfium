// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/utils/png_decode.h"

#include <stdint.h>

#include <vector>

#include "core/fxcodec/png/rust_png_ffi.rs.h"
#include "core/fxcrt/span.h"

std::vector<uint8_t> DecodePng(pdfium::span<const uint8_t> input,
                               bool reverse_byte_order,
                               int* width,
                               int* height) {
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  fxcodec::rust_png::PngHeaderInfo header_info;
  if (!fxcodec::rust_png::read_png_info(rust_input, header_info)) {
    return {};
  }
  std::vector<uint8_t> output(header_info.width * header_info.height * 4);
  rust::Slice<uint8_t> rust_dst{output.data(), output.size()};
  if (!fxcodec::rust_png::decode_png_to_buf(
          rust_input, rust_dst, header_info.width * 4, reverse_byte_order)) {
    return {};
  }
  *width = static_cast<int>(header_info.width);
  *height = static_cast<int>(header_info.height);
  return output;
}
