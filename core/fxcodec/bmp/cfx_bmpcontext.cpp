// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/bmp/cfx_bmpcontext.h"

#include <utility>

#include "core/fxcodec/bmp/bmp_decoder_delegate.h"
#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcrt/check.h"

namespace fxcodec {

CFX_BmpContext::CFX_BmpContext(BmpDecoderDelegate* pDelegate)
    : bmp_(this), delegate_(pDelegate) {}

CFX_BmpContext::~CFX_BmpContext() = default;

FX_FILESIZE CFX_BmpContext::GetAvailInput() const {
  return bmp_.GetAvailInput();
}

void CFX_BmpContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
  bmp_.SetInputBuffer(std::move(codec_memory));
}

ProgressiveDecoderContext::Status CFX_BmpContext::DecodeImage(
    size_t frame_index) {
  return bmp_.DecodeImage();
}

ProgressiveDecoderContext::Status CFX_BmpContext::ReadHeaderMetadata(
    ImageHeaderMetadata* metadata) {
  DCHECK(metadata);
  DCHECK(metadata->pAttribute);

  ProgressiveDecoderContext::Status status = bmp_.ReadHeader();
  if (status != ProgressiveDecoderContext::Status::kSuccess) {
    return status;
  }

  metadata->width = bmp_.width();
  metadata->height = bmp_.height();
  metadata->is_top_down = bmp_.img_tb_flag();
  metadata->components = bmp_.components();
  metadata->palette = bmp_.palette();
  metadata->pAttribute->dpi_unit_ = CFX_DIBAttribute::kResUnitMeter;
  metadata->pAttribute->x_dpi_ = bmp_.dpi_x();
  metadata->pAttribute->y_dpi_ = bmp_.dpi_y();
  return ProgressiveDecoderContext::Status::kSuccess;
}

}  // namespace fxcodec
