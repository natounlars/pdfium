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

#ifndef PDF_ENABLE_XFA
#error "XFA Only"
#endif

class IFX_SeekableReadStream;

namespace fxcodec {

class CFX_DIBAttribute;
class ProgressiveDecoder;

class ProgressiveDecoderContext {
 public:
  static FXCODEC_IMAGE_TYPE DetectImageType(pdfium::span<const uint8_t> span);

  static std::unique_ptr<ProgressiveDecoderContext> Create(
      FXCODEC_IMAGE_TYPE image_type,
      ProgressiveDecoder* delegate,
      RetainPtr<IFX_SeekableReadStream> file);

  virtual ~ProgressiveDecoderContext() = default;

  virtual FX_FILESIZE GetAvailInput() const = 0;
  virtual bool Input(RetainPtr<CFX_CodecMemory> codec_memory) = 0;

  virtual FXCODEC_STATUS ReadHeader(CFX_DIBAttribute* pAttribute) = 0;
  virtual FXCODEC_STATUS StartDecode() = 0;
  virtual FXCODEC_STATUS ContinueDecode() = 0;
  virtual std::pair<FXCODEC_STATUS, size_t> GetFrames();
};

}  // namespace fxcodec

using fxcodec::ProgressiveDecoderContext;

#endif  // CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
