// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/bmp/bmp_decoder.h"

#include <memory>

#include "core/fxcodec/bmp/cfx_bmpcontext.h"
#include "core/fxcodec/progressive_decoder_context.h"

namespace fxcodec {

// static
std::unique_ptr<ProgressiveDecoderContext> BmpDecoder::StartDecode(
    ProgressiveDecoder* pDelegate) {
  return std::make_unique<CFX_BmpContext>(pDelegate);
}

}  // namespace fxcodec
