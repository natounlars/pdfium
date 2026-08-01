// Copyright 2025 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
#define CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_

#include <stdint.h>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcrt/fx_types.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"

#ifndef PDF_ENABLE_XFA
#error "XFA Only"
#endif

class CFX_DIBitmap;
struct CFX_GifPalette;
struct FX_RECT;

namespace fxcodec {

class ProgressiveDecoderContext {
 public:
  class Delegate {
   public:
    virtual ~Delegate() = default;

#ifdef PDF_ENABLE_XFA_BMP
    virtual bool BmpInputImagePositionBuf(uint32_t rcd_pos) = 0;
    virtual void BmpReadScanline(uint32_t row_num,
                                 pdfium::span<const uint8_t> row_buf) = 0;
    virtual FXCODEC_STATUS BmpStartDecode() = 0;
    virtual FXCODEC_STATUS BmpContinueDecode() = 0;
#endif  // PDF_ENABLE_XFA_BMP

#ifdef PDF_ENABLE_XFA_GIF
    virtual uint32_t GifCurrentPosition() const = 0;
    virtual bool GifInputRecordPositionBuf(
        uint32_t rcd_pos,
        const FX_RECT& img_rc,
        pdfium::span<CFX_GifPalette> pal_span,
        int32_t bg_index,
        int32_t trans_index) = 0;
    virtual void GifReadScanline(int32_t row_num,
                                 pdfium::span<uint8_t> row_buf) = 0;
    virtual FXCODEC_STATUS GifStartDecode() = 0;
    virtual FXCODEC_STATUS GifContinueDecode() = 0;
#endif  // PDF_ENABLE_XFA_GIF

#ifdef PDF_ENABLE_XFA_PNG
    virtual bool PngReadHeader(int width, int height, double* gamma) = 0;
    virtual pdfium::span<uint8_t> PngAskScanlineBuf(int line) = 0;
    virtual pdfium::span<uint8_t> PngAskImageBuf() = 0;
    virtual void PngFinishedDecoding() = 0;
    virtual FXCODEC_STATUS PngStartDecode() = 0;
    virtual FXCODEC_STATUS PngContinueDecode() = 0;
#endif  // PDF_ENABLE_XFA_PNG

    virtual FXCODEC_STATUS JpegStartDecode() = 0;
    virtual FXCODEC_STATUS JpegContinueDecode() = 0;
  };

  enum class Status : uint8_t {
    kError,
    kSuccess,
    kContinue,
  };

  virtual ~ProgressiveDecoderContext();

  virtual FX_FILESIZE GetAvailInput() const;
  virtual void Input(RetainPtr<CFX_CodecMemory> codec_memory);

  // Decoders that do not handle multiple frames will ignore the
  // `frame_index` argument. Callers should pass 0 in such cases.
  virtual Status DecodeImage(size_t frame_index);

  virtual FXCODEC_STATUS StartDecode(RetainPtr<CFX_DIBitmap> bitmap);
  virtual FXCODEC_STATUS ContinueDecode();
};

}  // namespace fxcodec

using fxcodec::ProgressiveDecoderContext;

#endif  // CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
