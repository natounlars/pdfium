// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/gif/gif_decoder.h"

#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/gif/cfx_gifcontext.h"
#include "core/fxge/dib/fx_dib.h"

namespace fxcodec {

// static
std::unique_ptr<ProgressiveDecoderContext> GifDecoder::StartDecode(
    Delegate* pDelegate) {
  return std::make_unique<CFX_GifContext>(pDelegate);
}

// static
GifDecoder::Status GifDecoder::ReadHeader(ProgressiveDecoderContext* context,
                                          int* width,
                                          int* height,
                                          pdfium::span<CFX_GifPalette>* palette,
                                          int* bg_index) {
  return context->GifReadHeader(width, height, palette, bg_index);
}

// static
std::pair<GifDecoder::Status, size_t> GifDecoder::LoadFrameInfo(
    ProgressiveDecoderContext* context) {
  return context->GifLoadFrameInfo();
}

// static
GifDecoder::Status GifDecoder::LoadFrame(ProgressiveDecoderContext* context,
                                         size_t frame_num) {
  return context->GifLoadFrame(frame_num);
}

// static
FX_FILESIZE GifDecoder::GetAvailInput(ProgressiveDecoderContext* context) {
  return context->GetAvailInput();
}

// static
bool GifDecoder::Input(ProgressiveDecoderContext* context,
                       RetainPtr<CFX_CodecMemory> codec_memory) {
  return context->Input(std::move(codec_memory));
}

}  // namespace fxcodec
