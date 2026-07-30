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

#ifdef PDF_ENABLE_XFA_BMP
ProgressiveDecoderContext::Status
ProgressiveDecoderContext::ReadHeaderWithPaletteAndAttribute(
    int32_t* width,
    int32_t* height,
    bool* tb_flag,
    int32_t* components,
    pdfium::span<const FX_ARGB>* palette,
    CFX_DIBAttribute* pAttribute) {
  return Status::kError;
}
#endif  // PDF_ENABLE_XFA_BMP

#ifdef PDF_ENABLE_XFA_GIF
ProgressiveDecoderContext::Status
ProgressiveDecoderContext::ReadHeaderWithGifPalette(
    int* width,
    int* height,
    pdfium::span<CFX_GifPalette>* pal_pp,
    int* bg_index) {
  return Status::kError;
}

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
bool ProgressiveDecoderContext::TiffLoadFrameInfo(
    int32_t frame,
    int32_t* width,
    int32_t* height,
    int32_t* comps,
    int32_t* bpc,
    CFX_DIBAttribute* pAttribute) {
  return false;
}

bool ProgressiveDecoderContext::TiffDecode(RetainPtr<CFX_DIBitmap> bitmap) {
  return false;
}
#endif  // PDF_ENABLE_XFA_TIFF

int ProgressiveDecoderContext::JpegReadHeader(int* width,
                                              int* height,
                                              int* nComps,
                                              CFX_DIBAttribute* pAttribute) {
  return kJpegError;
}

bool ProgressiveDecoderContext::JpegStartScanline() {
  return false;
}

int ProgressiveDecoderContext::JpegReadScanline(unsigned char* dest_buf) {
  return kJpegError;
}

}  // namespace fxcodec
