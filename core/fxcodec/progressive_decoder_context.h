// Copyright 2025 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
#define CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_

#include <stdint.h>

#include <memory>
#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcrt/fx_types.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"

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

#ifndef PDF_ENABLE_XFA
#error "XFA Only"
#endif

class CFX_DIBitmap;
class IFX_SeekableReadStream;

namespace fxcodec {

class CFX_DIBAttribute;
class ProgressiveDecoder;

class ProgressiveDecoderContext {
 public:
  static std::unique_ptr<ProgressiveDecoderContext> Create(
      FXCODEC_IMAGE_TYPE image_type,
      ProgressiveDecoder* delegate,
      RetainPtr<IFX_SeekableReadStream> file);

  virtual ~ProgressiveDecoderContext() = default;

  virtual FX_FILESIZE GetAvailInput() const;
  virtual bool Input(RetainPtr<CFX_CodecMemory> codec_memory);

  // JPEG virtual methods
  virtual int JpegReadHeader(int* width,
                             int* height,
                             int* nComps,
                             CFX_DIBAttribute* pAttribute);
  virtual bool JpegStartScanline();
  virtual int JpegReadScanline(uint8_t* dest_buf);

#ifdef PDF_ENABLE_XFA_BMP
  // BMP virtual methods
  virtual BmpDecoder::Status BmpReadHeader(int32_t* width,
                                           int32_t* height,
                                           bool* tb_flag,
                                           int32_t* components,
                                           pdfium::span<const FX_ARGB>* palette,
                                           CFX_DIBAttribute* pAttribute);
  virtual BmpDecoder::Status BmpDecodeImage();
#endif  // PDF_ENABLE_XFA_BMP

#ifdef PDF_ENABLE_XFA_GIF
  // GIF virtual methods
  virtual GifDecoder::Status GifReadHeader(
      int* width,
      int* height,
      pdfium::span<CFX_GifPalette>* palette,
      int* bg_index);
  virtual std::pair<GifDecoder::Status, size_t> GifLoadFrameInfo();
  virtual GifDecoder::Status GifLoadFrame(size_t frame_num);
#endif  // PDF_ENABLE_XFA_GIF

#ifdef PDF_ENABLE_XFA_PNG
  // PNG virtual methods
  virtual bool PngContinueDecode(RetainPtr<CFX_CodecMemory> codec_memory);
#endif  // PDF_ENABLE_XFA_PNG

#ifdef PDF_ENABLE_XFA_TIFF
  // TIFF virtual methods
  virtual bool TiffLoadFrameInfo(int32_t frame,
                                 int32_t* width,
                                 int32_t* height,
                                 int32_t* comps,
                                 int32_t* bpc,
                                 CFX_DIBAttribute* pAttribute);
  virtual bool TiffDecode(RetainPtr<CFX_DIBitmap> bitmap);
#endif  // PDF_ENABLE_XFA_TIFF
};

}  // namespace fxcodec

using fxcodec::ProgressiveDecoderContext;

#endif  // CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
