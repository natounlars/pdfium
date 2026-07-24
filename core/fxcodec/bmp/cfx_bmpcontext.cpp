// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/bmp/cfx_bmpcontext.h"

#include <utility>

#include "core/fxcrt/check.h"

namespace fxcodec {

CFX_BmpContext::CFX_BmpContext(BmpDecoderDelegate* pDelegate)
    : bmp_(this), delegate_(pDelegate) {}

CFX_BmpContext::~CFX_BmpContext() = default;

FX_FILESIZE CFX_BmpContext::GetAvailInput() const {
  return bmp_.GetAvailInput();
}

bool CFX_BmpContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
  bmp_.SetInputBuffer(std::move(codec_memory));
  return true;
}

BmpDecoder::Status CFX_BmpContext::BmpReadHeader(
    int32_t* width,
    int32_t* height,
    bool* tb_flag,
    int32_t* components,
    pdfium::span<const FX_ARGB>* palette,
    CFX_DIBAttribute* pAttribute) {
  DCHECK(pAttribute);
  BmpDecoder::Status status = bmp_.ReadHeader();
  if (status != BmpDecoder::Status::kSuccess) {
    return status;
  }
  *width = bmp_.width();
  *height = bmp_.height();
  *tb_flag = bmp_.img_tb_flag();
  *components = bmp_.components();
  *palette = bmp_.palette();
  pAttribute->dpi_unit_ = CFX_DIBAttribute::kResUnitMeter;
  pAttribute->x_dpi_ = bmp_.dpi_x();
  pAttribute->y_dpi_ = bmp_.dpi_y();
  return BmpDecoder::Status::kSuccess;
}

BmpDecoder::Status CFX_BmpContext::BmpDecodeImage() {
  return bmp_.DecodeImage();
}

}  // namespace fxcodec
