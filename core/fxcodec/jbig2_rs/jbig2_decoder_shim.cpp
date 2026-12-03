// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/jbig2_rs/jbig2_decoder_shim.h"

#include "core/fxcodec/fax/faxmodule.h"
#include "core/fxcrt/pauseindicator_iface.h"
#include "core/fxcrt/span.h"

namespace fxcodec::jbig2_rs {

PauseIndicator::PauseIndicator(PauseIndicatorIface* pause) : pause_(pause) {}

PauseIndicator::~PauseIndicator() = default;

bool PauseIndicator::IsNull() const {
  return !pause_;
}

bool PauseIndicator::NeedToPauseNow() const {
  return pause_->NeedToPauseNow();
}

uint32_t FaxG4Decode(rust::Slice<const uint8_t> src_buf,
                     uint32_t starting_bitpos,
                     int32_t width,
                     int32_t height,
                     int32_t pitch,
                     rust::Slice<uint8_t> dest_buf) {
  return FaxModule::FaxG4Decode(pdfium::span<const uint8_t>(src_buf),
                                starting_bitpos, width, height, pitch,
                                pdfium::span<uint8_t>(dest_buf));
}

}  // namespace fxcodec::jbig2_rs
