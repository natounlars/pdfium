// Copyright 2020 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/jpeg/jpeg_progressive_decoder.h"

#include <optional>
#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec.h"
#include "core/fxcodec/jpeg/jpeg_common.h"
#include "core/fxcodec/progressive_decoder.h"
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcodec/scanlinedecoder.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/fx_stream.h"
#include "core/fxcrt/unowned_ptr.h"
#include "core/fxge/dib/cfx_dibbase.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/dib/fx_dib.h"

namespace fxcodec {

namespace {

void RGB2BGR(uint8_t* buffer, int width = 1) {
  if (buffer && width > 0) {
    uint8_t temp;
    int i = 0;
    int j = 0;
    UNSAFE_TODO({
      for (; i < width; i++, j += 3) {
        temp = buffer[j];
        buffer[j] = buffer[j + 2];
        buffer[j + 2] = temp;
      }
    });
  }
}

}  // namespace

class CJpegContext final : public ProgressiveDecoderContext {
 public:
  explicit CJpegContext(ProgressiveDecoder* delegate);
  ~CJpegContext() override;

  FX_FILESIZE GetAvailInput() const override;
  bool Input(RetainPtr<CFX_CodecMemory> codec_memory) override;

  FXCODEC_STATUS ReadHeader(CFX_DIBAttribute* pAttribute) override;
  FXCODEC_STATUS StartDecode() override;
  FXCODEC_STATUS ContinueDecode() override;

  JpegCommon common_ = {};
  UnownedPtr<ProgressiveDecoder> const delegate_;
};

static void JpegLoadAttribute(const jpeg_decompress_struct& info,
                              CFX_DIBAttribute* pAttribute) {
  pAttribute->x_dpi_ = info.X_density;
  pAttribute->y_dpi_ = info.Y_density;
  pAttribute->dpi_unit_ =
      static_cast<CFX_DIBAttribute::ResUnit>(info.density_unit);
}

CJpegContext::CJpegContext(ProgressiveDecoder* delegate) : delegate_(delegate) {
  common_.cinfo.client_data = &common_;
  common_.cinfo.err = &common_.error_mgr;

  common_.error_mgr.error_exit = jpeg_common_error_fatal;
  common_.error_mgr.emit_message = jpeg_common_error_do_nothing_int;
  common_.error_mgr.output_message = jpeg_common_error_do_nothing;
  common_.error_mgr.format_message = jpeg_common_error_do_nothing_char;
  common_.error_mgr.reset_error_mgr = jpeg_common_error_do_nothing;

  common_.source_mgr.init_source = jpeg_common_src_do_nothing;
  common_.source_mgr.term_source = jpeg_common_src_do_nothing;
  common_.source_mgr.skip_input_data = jpeg_common_src_skip_data_or_record;
  common_.source_mgr.fill_input_buffer = jpeg_common_src_fill_buffer;
  common_.source_mgr.resync_to_restart = jpeg_common_src_resync;
}

CJpegContext::~CJpegContext() {
  jpeg_destroy_decompress(&common_.cinfo);
}

FX_FILESIZE CJpegContext::GetAvailInput() const {
  return static_cast<FX_FILESIZE>(common_.source_mgr.bytes_in_buffer);
}

bool CJpegContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
  pdfium::span<uint8_t> src_buf = codec_memory->GetUnconsumedSpan();
  if (common_.skip_size) {
    if (common_.skip_size > src_buf.size()) {
      common_.source_mgr.bytes_in_buffer = 0;
      common_.skip_size -= src_buf.size();
      return true;
    }
    src_buf = src_buf.subspan(common_.skip_size);
    common_.skip_size = 0;
  }
  common_.source_mgr.next_input_byte = src_buf.data();
  common_.source_mgr.bytes_in_buffer = src_buf.size();
  return true;
}

FXCODEC_STATUS CJpegContext::ReadHeader(CFX_DIBAttribute* pAttribute) {
  Input(delegate_->codec_memory_);
  while (true) {
    int ret = jpeg_common_read_header(&common_, TRUE);
    if (ret == -1) {
      return FXCODEC_STATUS::kError;
    }
    if (ret == JPEG_HEADER_OK) {
      delegate_->src_width_ = common_.cinfo.image_width;
      delegate_->src_height_ = common_.cinfo.image_height;
      delegate_->src_components_count_ = common_.cinfo.num_components;
      delegate_->src_bits_per_component_ = 8;
      if (pAttribute) {
        JpegLoadAttribute(common_.cinfo, pAttribute);
      }
      return FXCODEC_STATUS::kFrameReady;
    }
    if (ret == JPEG_SUSPENDED) {
      FXCODEC_STATUS error_status = FXCODEC_STATUS::kError;
      if (!delegate_->JpegReadMoreData(&error_status)) {
        return error_status;
      }
      continue;
    }
    return FXCODEC_STATUS::kError;
  }
}

FXCODEC_STATUS CJpegContext::StartDecode() {
  common_.cinfo.scale_denom = 1;
  while (!jpeg_common_start_decompress(&common_)) {
    FXCODEC_STATUS error_status = FXCODEC_STATUS::kError;
    if (!delegate_->JpegReadMoreData(&error_status)) {
      delegate_->device_bitmap_ = nullptr;
      delegate_->file_ = nullptr;
      return error_status;
    }
  }
  delegate_->decode_buf_.resize(delegate_->GetScanlineSize());
  FXDIB_ResampleOptions options;
  options.bInterpolateBilinear = true;
  delegate_->weight_horz_.CalculateWeights(
      delegate_->src_width_, 0, delegate_->src_width_, delegate_->src_width_, 0,
      delegate_->src_width_, options);
  switch (delegate_->src_components_count_) {
    case 1:
      delegate_->src_format_ = ProgressiveDecoder::FXCodec_8bppGray;
      break;
    case 3:
      delegate_->src_format_ = ProgressiveDecoder::FXCodec_Rgb;
      break;
    case 4:
      delegate_->src_format_ = ProgressiveDecoder::FXCodec_Cmyk;
      break;
  }
  delegate_->SetTransMethod();
  return FXCODEC_STATUS::kDecodeToBeContinued;
}

FXCODEC_STATUS CJpegContext::ContinueDecode() {
  while (true) {
    uint8_t* dest_buf = delegate_->decode_buf_.data();
    int nlines = jpeg_common_read_scanlines(&common_, &dest_buf, 1);
    if (nlines == -1) {
      return FXCODEC_STATUS::kError;
    }
    if (nlines != 1) {
      FXCODEC_STATUS error_status = FXCODEC_STATUS::kDecodeFinished;
      if (delegate_->JpegReadMoreData(&error_status)) {
        continue;
      }
      delegate_->device_bitmap_ = nullptr;
      delegate_->file_ = nullptr;
      return error_status;
    }
    if (delegate_->src_format_ == ProgressiveDecoder::FXCodec_Rgb) {
      RGB2BGR(UNSAFE_TODO(delegate_->decode_buf_.data()),
              delegate_->src_width_);
    }
    if (delegate_->src_row_ >= delegate_->src_height_) {
      delegate_->device_bitmap_ = nullptr;
      delegate_->file_ = nullptr;
      return FXCODEC_STATUS::kDecodeFinished;
    }
    delegate_->Resample(delegate_->device_bitmap_, delegate_->src_row_,
                        delegate_->decode_buf_.data(), delegate_->src_format_);
    delegate_->src_row_++;
  }
}

// static
std::unique_ptr<ProgressiveDecoderContext> JpegProgressiveDecoder::Start(
    ProgressiveDecoder* delegate) {
  auto context = std::make_unique<CJpegContext>(delegate);
  if (!jpeg_common_create_decompress(&context->common_)) {
    return nullptr;
  }
  context->common_.cinfo.src = &context->common_.source_mgr;
  context->common_.skip_size = 0;
  return context;
}

}  // namespace fxcodec
