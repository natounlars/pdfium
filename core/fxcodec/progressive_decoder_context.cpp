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

#ifdef PDF_ENABLE_XFA_GIF
std::pair<ProgressiveDecoderContext::Status, size_t>
ProgressiveDecoderContext::ReadFrameInfo() {
  return {Status::kError, 0};
}
#endif  // PDF_ENABLE_XFA_GIF

#ifdef PDF_ENABLE_XFA_PNG
bool ProgressiveDecoderContext::PngContinueDecode(
    RetainPtr<CFX_CodecMemory> codec_memory) {
  return false;
}
#endif  // PDF_ENABLE_XFA_PNG

#ifdef PDF_ENABLE_XFA_TIFF
bool ProgressiveDecoderContext::TiffDecode(RetainPtr<CFX_DIBitmap> bitmap) {
  return false;
}
#endif  // PDF_ENABLE_XFA_TIFF

bool ProgressiveDecoderContext::JpegStartScanline() {
  return false;
}

int ProgressiveDecoderContext::JpegReadScanline(unsigned char* dest_buf) {
  return kJpegError;
}

}  // namespace fxcodec
