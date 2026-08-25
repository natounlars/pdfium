// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/utils/png_encode.h"

#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "core/fxcodec/png/rust_png_ffi.rs.h"
#include "core/fxcrt/span.h"

std::vector<uint8_t> EncodeBGRPng(pdfium::span<const uint8_t> input,
                                  int width,
                                  int height,
                                  int row_byte_width) {
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  rust::Vec<uint8_t> rust_output = fxcodec::rust_png::encode_png(
      rust_input, static_cast<uint32_t>(width), static_cast<uint32_t>(height),
      static_cast<size_t>(row_byte_width), fxcodec::rust_png::ColorFormat::Bgr);
  return std::vector<uint8_t>(rust_output.begin(), rust_output.end());
}

std::vector<uint8_t> EncodeRGBAPng(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width) {
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  rust::Vec<uint8_t> rust_output = fxcodec::rust_png::encode_png(
      rust_input, static_cast<uint32_t>(width), static_cast<uint32_t>(height),
      static_cast<size_t>(row_byte_width),
      fxcodec::rust_png::ColorFormat::Rgba);
  return std::vector<uint8_t>(rust_output.begin(), rust_output.end());
}

std::vector<uint8_t> EncodeBGRAPng(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width,
                                   bool discard_transparency) {
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  rust::Vec<uint8_t> rust_output = fxcodec::rust_png::encode_png(
      rust_input, static_cast<uint32_t>(width), static_cast<uint32_t>(height),
      static_cast<size_t>(row_byte_width),
      discard_transparency
          ? fxcodec::rust_png::ColorFormat::BgraDiscardTransparency
          : fxcodec::rust_png::ColorFormat::Bgra);
  return std::vector<uint8_t>(rust_output.begin(), rust_output.end());
}

std::vector<uint8_t> EncodeGrayPng(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width) {
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  rust::Vec<uint8_t> rust_output = fxcodec::rust_png::encode_png(
      rust_input, static_cast<uint32_t>(width), static_cast<uint32_t>(height),
      static_cast<size_t>(row_byte_width),
      fxcodec::rust_png::ColorFormat::Gray);
  return std::vector<uint8_t>(rust_output.begin(), rust_output.end());
}
