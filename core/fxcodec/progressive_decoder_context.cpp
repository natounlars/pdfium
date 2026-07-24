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
FXCODEC_IMAGE_TYPE ProgressiveDecoderContext::DetectImageType(
    pdfium::span<const uint8_t> span) {
  if (span.size() < 2) {
    return FXCODEC_IMAGE_UNKNOWN;
  }
#ifdef PDF_ENABLE_XFA_BMP
  if (span[0] == 'B' && span[1] == 'M') {
    return FXCODEC_IMAGE_BMP;
  }
#endif  // PDF_ENABLE_XFA_BMP
#ifdef PDF_ENABLE_XFA_GIF
  if (span.size() >= 3 && span[0] == 'G' && span[1] == 'I' && span[2] == 'F') {
    return FXCODEC_IMAGE_GIF;
  }
#endif  // PDF_ENABLE_XFA_GIF
  if (span[0] == 0xFF && span[1] == 0xD8) {
    return FXCODEC_IMAGE_JPG;
  }
#ifdef PDF_ENABLE_XFA_PNG
  if (span.size() >= 4 && span[0] == 0x89 && span[1] == 'P' && span[2] == 'N' &&
      span[3] == 'G') {
    return FXCODEC_IMAGE_PNG;
  }
#endif  // PDF_ENABLE_XFA_PNG
#ifdef PDF_ENABLE_XFA_TIFF
  if (span.size() >= 4 && ((span[0] == 'I' && span[1] == 'I' &&
                            span[2] == 0x2A && span[3] == 0x00) ||
                           (span[0] == 'M' && span[1] == 'M' &&
                            span[2] == 0x00 && span[3] == 0x2A))) {
    return FXCODEC_IMAGE_TIFF;
  }
#endif  // PDF_ENABLE_XFA_TIFF
  return FXCODEC_IMAGE_UNKNOWN;
}

// static
std::unique_ptr<ProgressiveDecoderContext> ProgressiveDecoderContext::Create(
    FXCODEC_IMAGE_TYPE image_type,
    ProgressiveDecoder* delegate,
    RetainPtr<IFX_SeekableReadStream> file) {
  switch (image_type) {
    case FXCODEC_IMAGE_JPG:
      return JpegProgressiveDecoder::Start(delegate);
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
      return TiffDecoder::CreateDecoder(delegate, std::move(file));
#endif  // PDF_ENABLE_XFA_TIFF
    default:
      return nullptr;
  }
}

std::pair<FXCODEC_STATUS, size_t> ProgressiveDecoderContext::GetFrames() {
  return {FXCODEC_STATUS::kDecodeReady, 1};
}

}  // namespace fxcodec
