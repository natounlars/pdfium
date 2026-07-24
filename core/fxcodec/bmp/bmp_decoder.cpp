// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/bmp/bmp_decoder.h"

#include <utility>

#include "core/fxcodec/bmp/cfx_bmpcontext.h"
#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcrt/check.h"

namespace fxcodec {

// static
std::unique_ptr<ProgressiveDecoderContext> BmpDecoder::StartDecode(
    BmpDecoderDelegate* pDelegate) {
  return std::make_unique<CFX_BmpContext>(pDelegate);
}

// static
BmpDecoder::Status BmpDecoder::ReadHeader(ProgressiveDecoderContext* context,
                                          int32_t* width,
                                          int32_t* height,
                                          bool* tb_flag,
                                          int32_t* components,
                                          pdfium::span<const FX_ARGB>* palette,
                                          CFX_DIBAttribute* pAttribute) {
  return context->BmpReadHeader(width, height, tb_flag, components, palette,
                                pAttribute);
}

// static
BmpDecoder::Status BmpDecoder::DecodeImage(ProgressiveDecoderContext* context) {
  return context->BmpDecodeImage();
}

// static
FX_FILESIZE BmpDecoder::GetAvailInput(ProgressiveDecoderContext* context) {
  return context->GetAvailInput();
}

// static
bool BmpDecoder::Input(ProgressiveDecoderContext* context,
                       RetainPtr<CFX_CodecMemory> codec_memory) {
  return context->Input(std::move(codec_memory));
}

}  // namespace fxcodec
