// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_
#define CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_

#include <stdint.h>

#include <memory>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcrt/fx_types.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"

#ifndef PDF_ENABLE_XFA_BMP
#error "BMP must be enabled"
#endif

#ifndef PDF_USE_SKIA
#error "Skia must be enabled"
#endif

namespace fxcodec {

class CFX_DIBAttribute;
class ProgressiveDecoderContext;

// BMP decoder that uses the Skia library to decode pixels. (Whether
// `SkBmpDecoder` vs `SkBmpRustDecoder` is used depends on whether the build
// configuration sets certain macro definitions like `PDF_ENABLE_RUST_BMP`).
class SkiaBmpDecoder {
 public:
  class Delegate {
   public:
    virtual bool BmpInputImagePositionBuf(uint32_t rcd_pos) = 0;
    virtual void BmpReadScanline(uint32_t row_num,
                                 pdfium::span<const uint8_t> row_buf) = 0;
  };

  enum class Status : uint8_t { kFail, kSuccess, kContinue };

  static std::unique_ptr<ProgressiveDecoderContext> StartDecode(
      Delegate* pDelegate);
  static Status ReadHeader(ProgressiveDecoderContext* context,
                           int32_t* width,
                           int32_t* height,
                           bool* tb_flag,
                           int32_t* components,
                           pdfium::span<const FX_ARGB>* palette,
                           CFX_DIBAttribute* pAttribute);
  static Status LoadImage(ProgressiveDecoderContext* context);
  static FX_FILESIZE GetAvailInput(ProgressiveDecoderContext* context);
  static bool Input(ProgressiveDecoderContext* context,
                    RetainPtr<CFX_CodecMemory> codec_memory);

  SkiaBmpDecoder() = delete;
  SkiaBmpDecoder(const SkiaBmpDecoder&) = delete;
  SkiaBmpDecoder& operator=(const SkiaBmpDecoder&) = delete;
};

using BmpDecoder = SkiaBmpDecoder;

}  // namespace fxcodec

using BmpDecoder = fxcodec::BmpDecoder;

#endif  // CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_
