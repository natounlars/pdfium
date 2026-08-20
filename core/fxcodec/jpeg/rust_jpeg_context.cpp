// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/jpeg/rust_jpeg_context.h"

#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/jpeg/rust_jpeg_ffi.rs.h"
#include "core/fxcodec/progressive_decoder_context_delegate.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/cfx_dibitmap.h"

namespace fxcodec {

RustJpegContext::RustJpegContext(ProgressiveDecoderContextDelegate* delegate)
    : delegate_(delegate) {}

RustJpegContext::~RustJpegContext() = default;

bool RustJpegContext::ReadHeader(RetainPtr<CFX_CodecMemory> codec_memory) {
  if (state_ == State::kGotHeader || state_ == State::kFinishedDecoding) {
    return true;
  }
  if (state_ == State::kError) {
    return false;
  }

  CHECK_EQ(state_, State::kNoDecoder);

  if (!codec_memory_) {
    codec_memory_ = codec_memory;
  }
  CHECK_EQ(&*codec_memory_, &*codec_memory);

  pdfium::span<const uint8_t> src_span = codec_memory_->GetBufferSpan();
  rust_jpeg::JpegHeaderInfo header_info{};
  rust::Slice<const uint8_t> src_slice(src_span.data(), src_span.size());
  if (!rust_jpeg::read_jpeg_info(src_slice, header_info)) {
    return false;
  }

  width_ = header_info.width;
  height_ = header_info.height;
  num_components_ = header_info.num_components;

  if (!delegate_->PrepareDirectOutput(
          width_, height_, ProgressiveDecoderContextDelegate::Format::kArgb)) {
    state_ = State::kError;
    return false;
  }
  state_ = State::kGotHeader;
  return true;
}

bool RustJpegContext::ProcessData(RetainPtr<CFX_CodecMemory> codec_memory) {
  if (state_ == State::kNoDecoder) {
    if (!ReadHeader(std::move(codec_memory))) {
      return false;
    }
    if (state_ == State::kNoDecoder) {
      return true;
    }
  }

  if (state_ == State::kGotHeader) {
    pdfium::span<const uint8_t> src_span = codec_memory_->GetBufferSpan();
    rust::Slice<const uint8_t> src_slice(src_span.data(), src_span.size());

    pdfium::span<uint8_t> dst_buffer = delegate_->AskImageBuf();
    FX_SAFE_SIZE_T row_bytes = dst_buffer.size();
    row_bytes /= height_;

    rust::Slice<uint8_t> out_slice(dst_buffer.data(), dst_buffer.size());
    if (!rust_jpeg::decode_jpeg_to_buf(src_slice, out_slice,
                                       row_bytes.ValueOrDie())) {
      state_ = State::kError;
      return false;
    }
    state_ = State::kFinishedDecoding;
    return true;
  }

  CHECK_EQ(state_, State::kFinishedDecoding);
  return true;
}

void RustJpegContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
  codec_memory_ = std::move(codec_memory);
}

FXCODEC_STATUS RustJpegContext::StartDecode(RetainPtr<CFX_DIBitmap> bitmap) {
  bitmap_ = std::move(bitmap);
  CHECK_EQ(bitmap_->GetFormat(), FXDIB_Format::kBgra);
  FXCODEC_STATUS status = FXCODEC_STATUS::kDecodeToBeContinued;
  if (!delegate_->ReadMoreData(0, &status)) {
    return status;
  }
  return FXCODEC_STATUS::kDecodeToBeContinued;
}

FXCODEC_STATUS RustJpegContext::ContinueDecode() {
  FXCODEC_STATUS status = FXCODEC_STATUS::kDecodeFinished;
  while (state_ != State::kFinishedDecoding) {
    if (!ProcessData(codec_memory_)) {
      status = FXCODEC_STATUS::kError;
      break;
    }
    if (state_ == State::kFinishedDecoding) {
      break;
    }
    status = FXCODEC_STATUS::kError;
    if (!delegate_->ReadMoreData(std::nullopt, &status)) {
      break;
    }
  }
  bitmap_ = nullptr;
  return state_ == State::kFinishedDecoding ? FXCODEC_STATUS::kDecodeFinished
                                            : status;
}

}  // namespace fxcodec
