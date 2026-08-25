// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/image_diff/image_diff_png.h"

#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "core/fxcodec/png/rust_png_ffi.rs.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/numerics/safe_conversions.h"
#include "core/fxcrt/span.h"

namespace image_diff_png {

namespace {

std::vector<uint8_t> ConvertRustVec(rust::Vec<uint8_t> rust_vec) {
  return std::vector<uint8_t>(rust_vec.begin(), rust_vec.end());
}

}  // namespace

std::vector<uint8_t> DecodePNG(pdfium::span<const uint8_t> input,
                               bool reverse_byte_order,
                               int* width,
                               int* height) {
  CHECK(width);
  CHECK(height);

  rust::Slice<const uint8_t> src_slice(input.data(), input.size());
  fxcodec::rust_png::PngHeaderInfo header_info{};
  if (!fxcodec::rust_png::read_png_info(src_slice, header_info)) {
    return {};
  }
  if (header_info.width == 0 || header_info.height == 0) {
    return {};
  }

  size_t w = header_info.width;
  size_t h = header_info.height;
  size_t pitch = w * 4;
  std::vector<uint8_t> output(pitch * h);
  rust::Slice<uint8_t> dst_slice(output.data(), output.size());
  if (!fxcodec::rust_png::decode_png_to_buf(src_slice, dst_slice, pitch,
                                            reverse_byte_order)) {
    return {};
  }

  *width = pdfium::checked_cast<int>(header_info.width);
  *height = pdfium::checked_cast<int>(header_info.height);
  return output;
}

std::vector<uint8_t> EncodeBGRPNG(pdfium::span<const uint8_t> input,
                                  int width,
                                  int height,
                                  int row_byte_width) {
  if (width <= 0 || height <= 0 || row_byte_width <= 0) {
    return {};
  }
  rust::Slice<const uint8_t> src_slice(input.data(), input.size());
  return ConvertRustVec(fxcodec::rust_png::encode_png(
      src_slice, pdfium::checked_cast<uint32_t>(width),
      pdfium::checked_cast<uint32_t>(height),
      pdfium::checked_cast<size_t>(row_byte_width),
      fxcodec::rust_png::ColorFormat::Bgr));
}

std::vector<uint8_t> EncodeRGBAPNG(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width) {
  if (width <= 0 || height <= 0 || row_byte_width <= 0) {
    return {};
  }
  rust::Slice<const uint8_t> src_slice(input.data(), input.size());
  return ConvertRustVec(fxcodec::rust_png::encode_png(
      src_slice, pdfium::checked_cast<uint32_t>(width),
      pdfium::checked_cast<uint32_t>(height),
      pdfium::checked_cast<size_t>(row_byte_width),
      fxcodec::rust_png::ColorFormat::Rgba));
}

std::vector<uint8_t> EncodeBGRAPNG(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width,
                                   bool discard_transparency) {
  if (width <= 0 || height <= 0 || row_byte_width <= 0) {
    return {};
  }
  rust::Slice<const uint8_t> src_slice(input.data(), input.size());
  return ConvertRustVec(fxcodec::rust_png::encode_png(
      src_slice, pdfium::checked_cast<uint32_t>(width),
      pdfium::checked_cast<uint32_t>(height),
      pdfium::checked_cast<size_t>(row_byte_width),
      discard_transparency
          ? fxcodec::rust_png::ColorFormat::BgraDiscardTransparency
          : fxcodec::rust_png::ColorFormat::Bgra));
}

std::vector<uint8_t> EncodeGrayPNG(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width) {
  if (width <= 0 || height <= 0 || row_byte_width <= 0) {
    return {};
  }
  rust::Slice<const uint8_t> src_slice(input.data(), input.size());
  return ConvertRustVec(fxcodec::rust_png::encode_png(
      src_slice, pdfium::checked_cast<uint32_t>(width),
      pdfium::checked_cast<uint32_t>(height),
      pdfium::checked_cast<size_t>(row_byte_width),
      fxcodec::rust_png::ColorFormat::Gray));
}

}  // namespace image_diff_png
