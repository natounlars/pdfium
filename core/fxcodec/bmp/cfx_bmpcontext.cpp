// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/bmp/cfx_bmpcontext.h"

#include <optional>
#include <utility>

#include "core/fxcodec/fx_codec.h"
#include "core/fxcodec/progressive_decoder.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/fx_stream.h"
#include "core/fxcrt/stl_util.h"
#include "core/fxge/dib/cfx_dibitmap.h"

namespace fxcodec {

CFX_BmpContext::CFX_BmpContext(ProgressiveDecoder* pDelegate)
    : bmp_(this), delegate_(pDelegate) {}

CFX_BmpContext::~CFX_BmpContext() = default;

FX_FILESIZE CFX_BmpContext::GetAvailInput() const {
  return bmp_.GetAvailInput();
}

bool CFX_BmpContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
  bmp_.SetInputBuffer(std::move(codec_memory));
  return true;
}

FXCODEC_STATUS CFX_BmpContext::ReadHeader(CFX_DIBAttribute* pAttribute) {
  Input(delegate_->codec_memory_);
  pdfium::span<const FX_ARGB> palette;
  BmpDecoder::Status read_result = bmp_.ReadHeader();
  while (read_result == BmpDecoder::Status::kContinue) {
    FXCODEC_STATUS error_status = FXCODEC_STATUS::kError;
    if (!delegate_->BmpReadMoreData(this, &error_status)) {
      return error_status;
    }
    read_result = bmp_.ReadHeader();
  }

  if (read_result != BmpDecoder::Status::kSuccess) {
    return FXCODEC_STATUS::kError;
  }

  delegate_->src_width_ = bmp_.width();
  delegate_->src_height_ = bmp_.height();
  delegate_->bmp_is_top_bottom_ = bmp_.img_tb_flag();
  delegate_->src_components_count_ = bmp_.components();
  palette = bmp_.palette();
  if (pAttribute) {
    pAttribute->dpi_unit_ = CFX_DIBAttribute::kResUnitMeter;
    pAttribute->x_dpi_ = bmp_.dpi_x();
    pAttribute->y_dpi_ = bmp_.dpi_y();
  }

  FXDIB_Format format = FXDIB_Format::kInvalid;
  switch (delegate_->src_components_count_) {
    case 1:
      delegate_->src_format_ = ProgressiveDecoder::FXCodec_8bppRgb;
      format = FXDIB_Format::k8bppRgb;
      break;
    case 3:
      delegate_->src_format_ = ProgressiveDecoder::FXCodec_Rgb;
      format = FXDIB_Format::kBgr;
      break;
    case 4:
      delegate_->src_format_ = ProgressiveDecoder::FXCodec_Rgb32;
      format = FXDIB_Format::kBgrx;
      break;
    default:
      return FXCODEC_STATUS::kError;
  }

  static constexpr uint32_t kNoPitch = 0;
  std::optional<CFX_DIBitmap::PitchAndSize> needed_data =
      CFX_DIBitmap::CalculatePitchAndSize(
          delegate_->src_width_, delegate_->src_height_, format, kNoPitch);
  if (!needed_data.has_value()) {
    return FXCODEC_STATUS::kError;
  }

  uint32_t available_data = pdfium::checked_cast<uint32_t>(
      delegate_->file_->GetSize() - delegate_->offset_ + GetAvailInput());
  if (needed_data.value().size / delegate_->src_components_count_ >
      available_data) {
    return FXCODEC_STATUS::kError;
  }

  delegate_->src_bits_per_component_ = 8;
  if (!palette.empty()) {
    delegate_->src_palette_.resize(palette.size());
    fxcrt::Copy(palette, delegate_->src_palette_);
  } else {
    delegate_->src_palette_.clear();
  }
  return FXCODEC_STATUS::kFrameReady;
}

FXCODEC_STATUS CFX_BmpContext::StartDecode() {
  delegate_->SetTransMethod();
  delegate_->decode_buf_.resize(delegate_->GetScanlineSize());
  FXDIB_ResampleOptions options;
  options.bInterpolateBilinear = true;
  delegate_->weight_horz_.CalculateWeights(
      delegate_->src_width_, 0, delegate_->src_width_, delegate_->src_width_, 0,
      delegate_->src_width_, options);
  return FXCODEC_STATUS::kDecodeToBeContinued;
}

FXCODEC_STATUS CFX_BmpContext::ContinueDecode() {
  BmpDecoder::Status read_res = bmp_.DecodeImage();
  while (read_res == BmpDecoder::Status::kContinue) {
    FXCODEC_STATUS error_status = FXCODEC_STATUS::kDecodeFinished;
    if (!delegate_->BmpReadMoreData(this, &error_status)) {
      delegate_->device_bitmap_ = nullptr;
      delegate_->file_ = nullptr;
      return error_status;
    }
    read_res = bmp_.DecodeImage();
  }

  delegate_->device_bitmap_ = nullptr;
  delegate_->file_ = nullptr;
  return read_res == BmpDecoder::Status::kSuccess
             ? FXCODEC_STATUS::kDecodeFinished
             : FXCODEC_STATUS::kError;
}

}  // namespace fxcodec
