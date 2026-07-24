// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/progressive_decoder_context.h"

#include <utility>

#include "core/fxcrt/fx_stream.h"
#include "core/fxge/dib/cfx_dibitmap.h"

#ifdef PDF_ENABLE_XFA_BMP
#if defined(PDF_ENABLE_RUST_BMP)
#include "core/fxcodec/bmp/skia_bmp_decoder.h"
#else
#include "core/fxcodec/bmp/bmp_decoder.h"
#endif
#endif  // PDF_ENABLE_XFA_BMP

#ifdef PDF_ENABLE_XFA_GIF
#include "core/fxcodec/gif/gif_decoder.h"
#endif  // PDF_ENABLE_XFA_GIF

#include "core/fxcodec/jpeg/jpeg_progressive_decoder.h"

#ifdef PDF_ENABLE_XFA_PNG
#if defined(PDF_USE_SKIA) && defined(PDF_ENABLE_RUST_PNG)
#include "core/fxcodec/png/skia_png_decoder.h"
#else
#include "core/fxcodec/png/libpng_png_decoder.h"
#endif
#endif  // PDF_ENABLE_XFA_PNG

#ifdef PDF_ENABLE_XFA_TIFF
#include "core/fxcodec/tiff/tiff_decoder.h"
#endif  // PDF_ENABLE_XFA_TIFF

#include "core/fxcodec/progressive_decoder.h"

namespace fxcodec {

// static
std::unique_ptr<ProgressiveDecoderContext> ProgressiveDecoderContext::Create(
    FXCODEC_IMAGE_TYPE image_type,
    ProgressiveDecoder* delegate,
    RetainPtr<IFX_SeekableReadStream> file) {
  switch (image_type) {
    case FXCODEC_IMAGE_JPG:
      return JpegProgressiveDecoder::Start();
#ifdef PDF_ENABLE_XFA_BMP
    case FXCODEC_IMAGE_BMP:
      return BmpDecoder::StartDecode(delegate);
#endif  // PDF_ENABLE_XFA_BMP
#ifdef PDF_ENABLE_XFA_GIF
    case FXCODEC_IMAGE_GIF:
      return GifDecoder::StartDecode(delegate);
#endif  // PDF_ENABLE_XFA_GIF
#ifdef PDF_ENABLE_XFA_PNG
    case FXCODEC_IMAGE_PNG:
      return PngDecoder::StartDecode(delegate);
#endif  // PDF_ENABLE_XFA_PNG
#ifdef PDF_ENABLE_XFA_TIFF
    case FXCODEC_IMAGE_TIFF:
      return TiffDecoder::CreateDecoder(std::move(file));
#endif  // PDF_ENABLE_XFA_TIFF
    default:
      return nullptr;
  }
}

FX_FILESIZE ProgressiveDecoderContext::GetAvailInput() const {
  return 0;
}

bool ProgressiveDecoderContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
  return false;
}

int ProgressiveDecoderContext::JpegReadHeader(int* width,
                                              int* height,
                                              int* nComps,
                                              CFX_DIBAttribute* pAttribute) {
  return -1;
}

bool ProgressiveDecoderContext::JpegStartScanline() {
  return false;
}

int ProgressiveDecoderContext::JpegReadScanline(uint8_t* dest_buf) {
  return -1;
}

#ifdef PDF_ENABLE_XFA_BMP
BmpDecoder::Status ProgressiveDecoderContext::BmpReadHeader(
    int32_t* width,
    int32_t* height,
    bool* tb_flag,
    int32_t* components,
    pdfium::span<const FX_ARGB>* palette,
    CFX_DIBAttribute* pAttribute) {
  return BmpDecoder::Status::kFail;
}

BmpDecoder::Status ProgressiveDecoderContext::BmpDecodeImage() {
  return BmpDecoder::Status::kFail;
}
#endif  // PDF_ENABLE_XFA_BMP

#ifdef PDF_ENABLE_XFA_GIF
GifDecoder::Status ProgressiveDecoderContext::GifReadHeader(
    int* width,
    int* height,
    pdfium::span<CFX_GifPalette>* palette,
    int* bg_index) {
  return GifDecoder::Status::kError;
}

std::pair<GifDecoder::Status, size_t>
ProgressiveDecoderContext::GifLoadFrameInfo() {
  return {GifDecoder::Status::kError, 0};
}

GifDecoder::Status ProgressiveDecoderContext::GifLoadFrame(size_t frame_num) {
  return GifDecoder::Status::kError;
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

}  // namespace fxcodec
