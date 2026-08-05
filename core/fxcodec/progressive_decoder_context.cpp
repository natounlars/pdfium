// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/progressive_decoder_context.h"

#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/dib/fx_dib.h"

namespace fxcodec {

ProgressiveDecoderContext::~ProgressiveDecoderContext() = default;

FX_FILESIZE ProgressiveDecoderContext::GetAvailInput() const {
  return 0;
}

void ProgressiveDecoderContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
}

bool ProgressiveDecoderContext::DetectImageType(ImageInfo* info,
                                                CFX_DIBAttribute* attribute) {
  return false;
}

FXDIB_Format ProgressiveDecoderContext::GetBitmapFormat(
    int bits_per_pixel) const {
  return FXDIB_Format::kBgra;
}

std::pair<FXCODEC_STATUS, size_t> ProgressiveDecoderContext::GetFrames() {
  return {FXCODEC_STATUS::kDecodeReady, 1};
}

FXCODEC_STATUS ProgressiveDecoderContext::StartDecode(
    RetainPtr<CFX_DIBitmap> bitmap) {
  return FXCODEC_STATUS::kError;
}

FXCODEC_STATUS ProgressiveDecoderContext::ContinueDecode() {
  return FXCODEC_STATUS::kError;
}

}  // namespace fxcodec
