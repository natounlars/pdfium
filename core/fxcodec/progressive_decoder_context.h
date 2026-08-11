// Copyright 2025 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
#define CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_

#include <stddef.h>
#include <stdint.h>

#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcodec/progressive_decoder_context_delegate.h"
#include "core/fxcrt/fx_types.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"

#ifndef PDF_ENABLE_XFA
#error "XFA Only"
#endif

class CFX_DIBitmap;

namespace fxcodec {

class ProgressiveDecoderContext {
 public:
  enum class ResUnit : uint16_t {
    kNone = 0,
    kInch,
    kCentimeter,
    kMeter,
  };

  struct ImageInfo {
    int width = 0;
    int height = 0;
    int components_count = 0;
    int bits_per_component = 0;
    int32_t x_dpi = -1;
    int32_t y_dpi = -1;
    ResUnit dpi_unit = ResUnit::kNone;
    ProgressiveDecoderContextDelegate::Format format =
        ProgressiveDecoderContextDelegate::Format::kInvalid;
    pdfium::span<const FX_ARGB> palette;
  };

  enum class Status : uint8_t {
    kError,
    kSuccess,
    kContinue,
  };

  virtual ~ProgressiveDecoderContext();

  virtual FX_FILESIZE GetAvailInput() const;
  virtual void Input(RetainPtr<CFX_CodecMemory> codec_memory);

  virtual bool DetectImageType(ImageInfo* info);
  virtual FXDIB_Format GetBitmapFormat(int bits_per_pixel) const;
  virtual std::pair<FXCODEC_STATUS, size_t> GetFrames();
  virtual FXCODEC_STATUS StartDecode(RetainPtr<CFX_DIBitmap> bitmap);
  virtual FXCODEC_STATUS ContinueDecode();
};

}  // namespace fxcodec

using fxcodec::ProgressiveDecoderContext;

#endif  // CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
