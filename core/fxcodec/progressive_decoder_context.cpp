// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/progressive_decoder_context.h"

#include "core/fxge/dib/cfx_dibitmap.h"

namespace fxcodec {

ProgressiveDecoderContext::~ProgressiveDecoderContext() = default;

FX_FILESIZE ProgressiveDecoderContext::GetAvailInput() const {
  return 0;
}

void ProgressiveDecoderContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
}

ProgressiveDecoderContext::Status ProgressiveDecoderContext::DecodeImage(
    size_t frame_index) {
  return Status::kError;
}

ProgressiveDecoderContext::Status ProgressiveDecoderContext::ReadHeaderMetadata(
    ImageHeaderMetadata* metadata) {
  return Status::kError;
}

std::pair<ProgressiveDecoderContext::Status, size_t>
ProgressiveDecoderContext::ReadFrameInfo() {
  return {Status::kError, 0};
}

bool ProgressiveDecoderContext::StartScanline() {
  return false;
}

ProgressiveDecoderContext::Status ProgressiveDecoderContext::DecodeScanline(
    pdfium::span<uint8_t> dest_buf) {
  return Status::kError;
}

bool ProgressiveDecoderContext::ContinueDecode(
    RetainPtr<CFX_CodecMemory> codec_memory) {
  return false;
}

bool ProgressiveDecoderContext::DecodeBitmap(RetainPtr<CFX_DIBitmap> bitmap) {
  return false;
}

}  // namespace fxcodec
