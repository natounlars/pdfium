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
#include "core/fxcrt/unowned_ptr.h"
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

struct ImageHeaderMetadata {
  int32_t width = 0;
  int32_t height = 0;
  int32_t components = 0;
  int32_t bpc = 8;
  bool is_top_down = false;
  pdfium::span<const FX_ARGB> palette;
#ifdef PDF_ENABLE_XFA_GIF
  pdfium::span<CFX_GifPalette> gif_palette;
  int32_t gif_bg_index = 0;
#endif  // PDF_ENABLE_XFA_GIF
  UnownedPtr<CFX_DIBAttribute> pAttribute;
};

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

  virtual Status ReadHeaderMetadata(ImageHeaderMetadata* metadata);

#ifdef PDF_ENABLE_XFA_GIF
  virtual std::pair<Status, size_t> ReadFrameInfo();
#endif  // PDF_ENABLE_XFA_GIF

#ifdef PDF_ENABLE_XFA_PNG
  virtual bool PngContinueDecode(RetainPtr<CFX_CodecMemory> codec_memory);
#endif  // PDF_ENABLE_XFA_PNG

#ifdef PDF_ENABLE_XFA_TIFF
  virtual bool TiffDecode(RetainPtr<CFX_DIBitmap> bitmap);
#endif  // PDF_ENABLE_XFA_TIFF

  // Result codes for JpegReadHeader()/JpegReadScanline():
  static constexpr int kJpegFatal = -1;
  static constexpr int kJpegOk = 0;
  static constexpr int kJpegError = 1;
  static constexpr int kJpegNeedsMoreInput = 2;

  virtual bool JpegStartScanline();
  virtual int JpegReadScanline(unsigned char* dest_buf);
};

}  // namespace fxcodec

using fxcodec::ProgressiveDecoderContext;

#endif  // CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
