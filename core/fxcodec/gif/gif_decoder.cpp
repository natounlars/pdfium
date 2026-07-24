// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/gif/gif_decoder.h"

#include <memory>

#include "core/fxcodec/gif/cfx_gifcontext.h"
#include "core/fxcodec/progressive_decoder_context.h"

namespace fxcodec {

// static
std::unique_ptr<ProgressiveDecoderContext> GifDecoder::StartDecode(
    ProgressiveDecoder* pDelegate) {
  return std::make_unique<CFX_GifContext>(pDelegate);
}

}  // namespace fxcodec
