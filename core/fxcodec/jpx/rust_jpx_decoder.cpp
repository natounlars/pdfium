// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/jpx/cjpx_decoder.h"

#include <stdio.h>

#include <string>
#include <utility>

#include "core/fxcodec/jpx/rust_jpx_ffi.rs.h"
#include "core/fxcrt/ptr_util.h"

namespace fxcodec {

namespace {

void LogDecodeFailure(const char* stage, rust::Str error) {
#if !defined(NDEBUG)
  fprintf(stderr, "Rust JPX %s failed: %s\n", stage,
          std::string(error).c_str());
#endif
}

}  // namespace

struct CJPX_Decoder::RustState {
  rust::Box<rust_jpx::Decoder> decoder;
  pdfium::raw_span<const uint8_t> source;
  uint8_t discard_levels;
  bool indexed;
  bool strict;
};

CJPX_Decoder::CJPX_Decoder(std::unique_ptr<RustState> state)
    : rust_state_(std::move(state)) {}

CJPX_Decoder::~CJPX_Decoder() = default;

std::unique_ptr<CJPX_Decoder> CJPX_Decoder::Create(
    pdfium::span<const uint8_t> source,
    ColorSpaceOption option,
    uint8_t discard_levels,
    bool strict) {
  if (discard_levels > kMaxResolutionsToSkip) {
    return nullptr;
  }
  auto decoder = rust_jpx::create();
  if (!decoder->inspect({source.data(), source.size()}, strict)) {
#if defined(PDF_ENABLE_RUST_JPEG2000_PDF_RECOVERY)
    if (!strict || !decoder->inspect({source.data(), source.size()}, false)) {
      LogDecodeFailure("inspection", decoder->error());
      return nullptr;
    }
    strict = false;
#else
    LogDecodeFailure("inspection", decoder->error());
    return nullptr;
#endif
  }
  return pdfium::WrapUnique(new CJPX_Decoder(std::make_unique<RustState>(
      RustState{std::move(decoder), source, discard_levels,
                option == ColorSpaceOption::kIndexed, strict})));
}

CJPX_Decoder::JpxImageInfo CJPX_Decoder::GetInfo() const {
  const auto info = rust_state_->decoder->info();
  ColorSpace colorspace = ColorSpace::kUnknown;
  switch (info.colorspace) {
    case rust_jpx::ColorSpace::Unknown:
      break;
    case rust_jpx::ColorSpace::Gray:
      colorspace = ColorSpace::kGray;
      break;
    case rust_jpx::ColorSpace::Rgb:
      colorspace = ColorSpace::kRgb;
      break;
    case rust_jpx::ColorSpace::Sycc:
      colorspace = ColorSpace::kSycc;
      break;
    case rust_jpx::ColorSpace::Cmyk:
      colorspace = ColorSpace::kCmyk;
      break;
  }
  return {info.width, info.height, info.channels, colorspace};
}

bool CJPX_Decoder::StartDecode() {
  const auto source = rust_state_->source;
  if (!rust_state_->decoder->decode(
          {source.data(), source.size()}, rust_state_->discard_levels,
          rust_state_->indexed, rust_state_->strict)) {
    LogDecodeFailure("decoding", rust_state_->decoder->error());
    return false;
  }
  return true;
}

bool CJPX_Decoder::Decode(pdfium::span<uint8_t> dest,
                          uint32_t pitch,
                          bool swap_rgb,
                          uint32_t components) {
  return rust_state_->decoder->write_pixels({dest.data(), dest.size()}, pitch,
                                           swap_rgb, components);
}

}  // namespace fxcodec
