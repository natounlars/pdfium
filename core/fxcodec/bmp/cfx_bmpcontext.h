// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_BMP_CFX_BMPCONTEXT_H_
#define CORE_FXCODEC_BMP_CFX_BMPCONTEXT_H_

#include "core/fxcodec/bmp/bmp_decoder.h"
#include "core/fxcodec/bmp/cfx_bmpdecompressor.h"
#include "core/fxcodec/bmp/fx_bmp.h"
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcrt/unowned_ptr.h"

namespace fxcodec {

class ProgressiveDecoder;

class CFX_BmpContext final : public ProgressiveDecoderContext {
 public:
  explicit CFX_BmpContext(ProgressiveDecoder* pDelegate);
  ~CFX_BmpContext() override;

  FX_FILESIZE GetAvailInput() const override;
  bool Input(RetainPtr<CFX_CodecMemory> codec_memory) override;

  FXCODEC_STATUS ReadHeader(CFX_DIBAttribute* pAttribute) override;
  FXCODEC_STATUS StartDecode() override;
  FXCODEC_STATUS ContinueDecode() override;

  CFX_BmpDecompressor bmp_;
  UnownedPtr<ProgressiveDecoder> const delegate_;
};

}  // namespace fxcodec

#endif  // CORE_FXCODEC_BMP_CFX_BMPCONTEXT_H_
