// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/bmp/cfx_bmpcontext.h"

#include <optional>
#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcodec/progressive_decoder_context_delegate.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/numerics/safe_conversions.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/dib/fx_dib.h"

namespace fxcodec {

CFX_BmpContext::CFX_BmpContext(ProgressiveDecoderContextDelegate* pDelegate)
    : bmp_(pDelegate), delegate_(pDelegate) {}

CFX_BmpContext::~CFX_BmpContext() = default;

FX_FILESIZE CFX_BmpContext::GetAvailInput() const {
  return bmp_.GetAvailInput();
}

void CFX_BmpContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
  bmp_.SetInputBuffer(std::move(codec_memory));
}

bool CFX_BmpContext::DetectImageType(ImageInfo* info,
                                     CFX_DIBAttribute* attribute) {
  DCHECK(info);
  pdfium::span<const FX_ARGB> palette;
  int width = 0;
  int height = 0;
  int components = 0;
  ProgressiveDecoderContext::Status read_result =
      ReadHeader(&width, &height, &components, &palette, attribute);
  while (read_result == ProgressiveDecoderContext::Status::kContinue) {
    FXCODEC_STATUS error_status = FXCODEC_STATUS::kError;
    if (!delegate_->ReadMoreData(std::nullopt, &error_status)) {
      return false;
    }
    read_result = ReadHeader(&width, &height, &components, &palette, attribute);
  }
  if (read_result != ProgressiveDecoderContext::Status::kSuccess) {
    return false;
  }
  FXDIB_Format format = FXDIB_Format::kInvalid;
  ProgressiveDecoderContextDelegate::Format src_format =
      ProgressiveDecoderContextDelegate::Format::kInvalid;
  switch (components) {
    case 1:
      src_format = ProgressiveDecoderContextDelegate::Format::k8bppRgb;
      format = FXDIB_Format::k8bppRgb;
      break;
    case 3:
      src_format = ProgressiveDecoderContextDelegate::Format::kBgr;
      format = FXDIB_Format::kBgr;
      break;
    case 4:
      src_format = ProgressiveDecoderContextDelegate::Format::kBgrx;
      format = FXDIB_Format::kBgrx;
      break;
    default:
      return false;
  }

  static constexpr uint32_t kNoPitch = 0;
  std::optional<CFX_DIBitmap::PitchAndSize> needed_data =
      CFX_DIBitmap::CalculatePitchAndSize(width, height, format, kNoPitch);
  if (!needed_data.has_value()) {
    return false;
  }
  uint32_t available_data = pdfium::checked_cast<uint32_t>(
      delegate_->GetTotalInputSize() - delegate_->GetCurrentInputPosition() +
      GetAvailInput());
  if (needed_data.value().size / components > available_data) {
    return false;
  }
  info->width = width;
  info->height = height;
  info->components_count = components;
  info->bits_per_component = 8;
  info->format = src_format;
  info->palette = palette;
  return true;
}

FXDIB_Format CFX_BmpContext::GetBitmapFormat(int bits_per_pixel) const {
  return bits_per_pixel <= 24 ? FXDIB_Format::kBgr : FXDIB_Format::kBgrx;
}

FXCODEC_STATUS CFX_BmpContext::StartDecode(RetainPtr<CFX_DIBitmap> bitmap) {
  ProgressiveDecoderContextDelegate::Format format =
      ProgressiveDecoderContextDelegate::Format::kInvalid;
  switch (bmp_.components()) {
    case 1:
      format = ProgressiveDecoderContextDelegate::Format::k8bppRgb;
      break;
    case 3:
      format = ProgressiveDecoderContextDelegate::Format::kBgr;
      break;
    case 4:
      format = ProgressiveDecoderContextDelegate::Format::kBgrx;
      break;
    default:
      return FXCODEC_STATUS::kError;
  }
  if (!delegate_->PrepareScanlineResampling(bmp_.width(), bmp_.height(), format,
                                            bmp_.palette())) {
    return FXCODEC_STATUS::kError;
  }
  return FXCODEC_STATUS::kDecodeToBeContinued;
}

FXCODEC_STATUS CFX_BmpContext::ContinueDecode() {
  ProgressiveDecoderContext::Status read_res = DecodeImage();
  while (read_res == ProgressiveDecoderContext::Status::kContinue) {
    FXCODEC_STATUS error_status = FXCODEC_STATUS::kDecodeFinished;
    if (!delegate_->ReadMoreData(std::nullopt, &error_status)) {
      return error_status;
    }
    read_res = DecodeImage();
  }
  return read_res == ProgressiveDecoderContext::Status::kSuccess
             ? FXCODEC_STATUS::kDecodeFinished
             : FXCODEC_STATUS::kError;
}

ProgressiveDecoderContext::Status CFX_BmpContext::DecodeImage() {
  return bmp_.DecodeImage();
}

ProgressiveDecoderContext::Status CFX_BmpContext::ReadHeader(
    int32_t* width,
    int32_t* height,
    int32_t* components,
    pdfium::span<const FX_ARGB>* palette,
    CFX_DIBAttribute* attribute) {
  DCHECK(attribute);

  ProgressiveDecoderContext::Status status = bmp_.ReadHeader();
  if (status != ProgressiveDecoderContext::Status::kSuccess) {
    return status;
  }

  *width = bmp_.width();
  *height = bmp_.height();
  *components = bmp_.components();
  *palette = bmp_.palette();
  attribute->dpi_unit_ = CFX_DIBAttribute::kResUnitMeter;
  attribute->x_dpi_ = bmp_.dpi_x();
  attribute->y_dpi_ = bmp_.dpi_y();
  return ProgressiveDecoderContext::Status::kSuccess;
}

}  // namespace fxcodec
