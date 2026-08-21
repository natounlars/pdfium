// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/jpeg/rust_scanline_decoder.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>

#include "core/fxcodec/jpeg/rust_jpeg_ffi.rs.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/span_util.h"

namespace fxcodec {

namespace {

pdfium::span<const uint8_t> JpegScanSOI(pdfium::span<const uint8_t> src_span) {
  if (src_span.size() < 2) {
    return src_span;
  }
  for (size_t offset = 0; offset + 1 < src_span.size(); ++offset) {
    if (src_span[offset] == 0xff && src_span[offset + 1] == 0xd8) {
      return src_span.subspan(offset);
    }
  }
  return src_span;
}

uint32_t ScaledJpegSize(uint32_t dim, uint32_t scale_denom) {
  return (dim + scale_denom - 1) / scale_denom;
}

}  // namespace

// static
std::unique_ptr<ScanlineDecoder> RustScanlineDecoder::Create(
    pdfium::span<const uint8_t> src_span,
    uint32_t width,
    uint32_t height,
    int num_components,
    bool color_transform,
    uint32_t scale_denom) {
  auto decoder = std::make_unique<RustScanlineDecoder>();
  if (!decoder->CreateImpl(src_span, width, height, num_components,
                           color_transform, scale_denom)) {
    return nullptr;
  }
  return decoder;
}

RustScanlineDecoder::RustScanlineDecoder() = default;

RustScanlineDecoder::~RustScanlineDecoder() = default;

bool RustScanlineDecoder::CreateImpl(pdfium::span<const uint8_t> src_span,
                                     uint32_t width,
                                     uint32_t height,
                                     int num_components,
                                     bool color_transform,
                                     uint32_t scale_denom) {
  src_span = JpegScanSOI(src_span);
  if (src_span.size() < 2) {
    return false;
  }

  rust_jpeg::JpegHeaderInfo header_info{};
  rust::Slice<const uint8_t> src_slice(src_span.data(), src_span.size());
  if (!rust_jpeg::read_jpeg_info(src_slice, header_info)) {
    return false;
  }

  orig_width_ = header_info.width;
  orig_height_ = header_info.height;
  if (orig_width_ < static_cast<int>(width) ||
      orig_height_ < static_cast<int>(height)) {
    return false;
  }

  DCHECK(scale_denom == 1 || scale_denom == 2 || scale_denom == 4 ||
         scale_denom == 8);

  comps_ = header_info.num_components;
  bpc_ = header_info.bits_per_component;

  constexpr int kDctSize = 8;
  const int max_h_samp = std::max<int>(1, header_info.max_h_samp);
  const int max_v_samp = std::max<int>(1, header_info.max_v_samp);
  if (orig_width_ % (max_h_samp * kDctSize) != 0 ||
      orig_height_ % (max_v_samp * kDctSize) != 0) {
    scale_denom = 1;
  }

  output_width_ = ScaledJpegSize(orig_width_, scale_denom);
  output_height_ = ScaledJpegSize(orig_height_, scale_denom);

  CalcPitch();

  FX_SAFE_SIZE_T buf_size = pitch_;
  buf_size *= output_height_;
  if (!buf_size.IsValid()) {
    return false;
  }
  decoded_image_ = DataVector<uint8_t>(buf_size.ValueOrDie());

  rust::Slice<uint8_t> out_slice(decoded_image_.data(), decoded_image_.size());
  if (!rust_jpeg::decode_jpeg_to_buf(src_slice, out_slice, pitch_,
                                     scale_denom)) {
    return false;
  }

  next_row_ = 0;
  return true;
}

bool RustScanlineDecoder::Rewind() {
  next_row_ = 0;
  return true;
}

pdfium::span<uint8_t> RustScanlineDecoder::GetNextLine() {
  if (next_row_ >= static_cast<uint32_t>(output_height_)) {
    return pdfium::span<uint8_t>();
  }

  size_t offset = next_row_ * pitch_;
  if (offset + pitch_ > decoded_image_.size()) {
    return pdfium::span<uint8_t>();
  }

  pdfium::span<uint8_t> result =
      pdfium::span<uint8_t>(decoded_image_).subspan(offset, pitch_);
  ++next_row_;
  return result;
}

uint32_t RustScanlineDecoder::GetSrcOffset() {
  return 0;
}

void RustScanlineDecoder::CalcPitch() {
  DCHECK_GT(output_width_, 0);
  pitch_ = static_cast<uint32_t>(output_width_) * comps_;
  pitch_ += 3;
  pitch_ /= 4;
  pitch_ *= 4;
}

// static
std::optional<JpegModule::ImageInfo> RustScanlineDecoder::LoadInfo(
    pdfium::span<const uint8_t> src_span) {
  src_span = JpegScanSOI(src_span);
  if (src_span.size() < 2) {
    return std::nullopt;
  }

  rust_jpeg::JpegHeaderInfo header_info{};
  rust::Slice<const uint8_t> src_slice(src_span.data(), src_span.size());
  if (!rust_jpeg::read_jpeg_info(src_slice, header_info)) {
    return std::nullopt;
  }

  JpegModule::ImageInfo info;
  info.width = header_info.width;
  info.height = header_info.height;
  info.num_components = header_info.num_components;
  info.color_transform = header_info.color_transform;
  info.bits_per_components = header_info.bits_per_component;
  return info;
}

}  // namespace fxcodec
