// Copyright 2025 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
#define CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_

#include <stdint.h>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcodec/progressive_decoder_delegate.h"
#include "core/fxcrt/fx_types.h"
#include "core/fxcrt/retain_ptr.h"

#ifndef PDF_ENABLE_XFA
#error "XFA Only"
#endif

class CFX_DIBitmap;

namespace fxcodec {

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

  virtual FXCODEC_STATUS StartDecode(RetainPtr<CFX_DIBitmap> bitmap);
  virtual FXCODEC_STATUS ContinueDecode();
};

}  // namespace fxcodec

using fxcodec::ProgressiveDecoderContext;

#endif  // CORE_FXCODEC_PROGRESSIVE_DECODER_CONTEXT_H_
