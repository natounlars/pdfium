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
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcodec/scanlinedecoder.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxge/dib/cfx_dibbase.h"
#include "core/fxge/dib/fx_dib.h"

class CJpegContext final : public ProgressiveDecoderContext {
 public:
  CJpegContext();
  ~CJpegContext() override;

  FX_FILESIZE GetAvailInput() const override;
  bool Input(RetainPtr<CFX_CodecMemory> codec_memory) override;
  int JpegReadHeader(int* width,
                     int* height,
                     int* nComps,
                     CFX_DIBAttribute* pAttribute) override;
  bool JpegStartScanline() override;
  int JpegReadScanline(uint8_t* dest_buf) override;

  JpegCommon common_ = {};
};

static void JpegLoadAttribute(const jpeg_decompress_struct& info,
                              CFX_DIBAttribute* pAttribute) {
  pAttribute->x_dpi_ = info.X_density;
  pAttribute->y_dpi_ = info.Y_density;
  pAttribute->dpi_unit_ =
      static_cast<CFX_DIBAttribute::ResUnit>(info.density_unit);
}

CJpegContext::CJpegContext() {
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

int CJpegContext::JpegReadHeader(int* width,
                                 int* height,
                                 int* nComps,
                                 CFX_DIBAttribute* pAttribute) {
  DCHECK(pAttribute);
  int ret = jpeg_common_read_header(&common_, TRUE);
  if (ret == -1) {
    return JpegProgressiveDecoder::kFatal;
  }
  if (ret == JPEG_SUSPENDED) {
    return JpegProgressiveDecoder::kNeedsMoreInput;
  }
  if (ret != JPEG_HEADER_OK) {
    return JpegProgressiveDecoder::kError;
  }
  *width = common_.cinfo.image_width;
  *height = common_.cinfo.image_height;
  *nComps = common_.cinfo.num_components;
  JpegLoadAttribute(common_.cinfo, pAttribute);
  return JpegProgressiveDecoder::kOk;
}

bool CJpegContext::JpegStartScanline() {
  common_.cinfo.scale_denom = 1;
  return !!jpeg_common_start_decompress(&common_);
}

int CJpegContext::JpegReadScanline(uint8_t* dest_buf) {
  int nlines = jpeg_common_read_scanlines(&common_, &dest_buf, 1);
  if (nlines == -1) {
    return JpegProgressiveDecoder::kFatal;
  }
  return nlines == 1 ? JpegProgressiveDecoder::kOk
                     : JpegProgressiveDecoder::kError;
}

namespace fxcodec {

// static
std::unique_ptr<ProgressiveDecoderContext> JpegProgressiveDecoder::Start() {
  auto context = std::make_unique<CJpegContext>();
  if (!jpeg_common_create_decompress(&context->common_)) {
    return nullptr;
  }
  context->common_.cinfo.src = &context->common_.source_mgr;
  context->common_.skip_size = 0;
  return context;
}

// static
int JpegProgressiveDecoder::ReadHeader(ProgressiveDecoderContext* context,
                                       int* width,
                                       int* height,
                                       int* nComps,
                                       CFX_DIBAttribute* pAttribute) {
  return context->JpegReadHeader(width, height, nComps, pAttribute);
}

// static
bool JpegProgressiveDecoder::StartScanline(ProgressiveDecoderContext* context) {
  return context->JpegStartScanline();
}

// static
int JpegProgressiveDecoder::ReadScanline(ProgressiveDecoderContext* context,
                                         unsigned char* dest_buf) {
  return context->JpegReadScanline(dest_buf);
}

// static
FX_FILESIZE JpegProgressiveDecoder::GetAvailInput(
    ProgressiveDecoderContext* context) {
  return context->GetAvailInput();
}

// static
bool JpegProgressiveDecoder::Input(ProgressiveDecoderContext* context,
                                   RetainPtr<CFX_CodecMemory> codec_memory) {
  return context->Input(std::move(codec_memory));
}

}  // namespace fxcodec
