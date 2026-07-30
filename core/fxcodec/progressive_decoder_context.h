// Copyright 2025 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
#define CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_

#include <stdint.h>

#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcrt/fx_types.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"

#ifndef PDF_ENABLE_XFA
#error "XFA Only"
#endif

#ifdef PDF_ENABLE_XFA_GIF
struct CFX_GifPalette;
#endif  // PDF_ENABLE_XFA_GIF

class CFX_DIBitmap;

namespace fxcodec {

class CFX_DIBAttribute;

class ProgressiveDecoderContext {
 public:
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

#ifdef PDF_ENABLE_XFA_BMP
  virtual Status ReadHeaderWithPaletteAndAttribute(
      int32_t* width,
      int32_t* height,
      bool* tb_flag,
      int32_t* components,
      pdfium::span<const FX_ARGB>* palette,
      CFX_DIBAttribute* pAttribute);
#endif  // PDF_ENABLE_XFA_BMP

#ifdef PDF_ENABLE_XFA_GIF
  virtual Status ReadHeaderWithGifPalette(int* width,
                                          int* height,
                                          pdfium::span<CFX_GifPalette>* pal_pp,
                                          int* bg_index);

  virtual std::pair<Status, size_t> ReadFrameInfo();
#endif  // PDF_ENABLE_XFA_GIF

#ifdef PDF_ENABLE_XFA_PNG
  virtual bool PngContinueDecode(RetainPtr<CFX_CodecMemory> codec_memory);
#endif  // PDF_ENABLE_XFA_PNG

#ifdef PDF_ENABLE_XFA_TIFF
  virtual bool TiffLoadFrameInfo(int32_t frame,
                                 int32_t* width,
                                 int32_t* height,
                                 int32_t* comps,
                                 int32_t* bpc,
                                 CFX_DIBAttribute* pAttribute);
  virtual bool TiffDecode(RetainPtr<CFX_DIBitmap> bitmap);
#endif  // PDF_ENABLE_XFA_TIFF

  // Result codes for JpegReadHeader()/JpegReadScanline():
  static constexpr int kJpegFatal = -1;
  static constexpr int kJpegOk = 0;
  static constexpr int kJpegError = 1;
  static constexpr int kJpegNeedsMoreInput = 2;

  virtual int JpegReadHeader(int* width,
                             int* height,
                             int* nComps,
                             CFX_DIBAttribute* pAttribute);
  virtual bool JpegStartScanline();
  virtual int JpegReadScanline(unsigned char* dest_buf);
};

}  // namespace fxcodec

using fxcodec::ProgressiveDecoderContext;

#endif  // CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
