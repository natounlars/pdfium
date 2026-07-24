// Copyright 2025 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/png/skia_png_decoder.h"

#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/codec_memory_sk_stream.h"
#include "core/fxcodec/png/png_decoder_delegate.h"
#include "core/fxcodec/progressive_decoder.h"
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/fx_stream.h"
#include "core/fxcrt/notreached.h"
#include "core/fxcrt/span.h"
#include "core/fxcrt/unowned_ptr.h"
#include "third_party/skia/include/codec/SkCodec.h"
#include "third_party/skia/include/core/SkStream.h"

#ifdef PDF_ENABLE_RUST_PNG
#include "third_party/skia/include/codec/SkPngRustDecoder.h"
#else
#include "third_party/skia/include/codec/SkPngDecoder.h"
#endif

namespace fxcodec {

namespace {

sk_sp<SkColorSpace> GetTargetColorSpace(double gamma) {
  const skcms_TransferFunction fn = {
      .g = static_cast<float>(1.0 / gamma),
      .a = 1.0f,
  };
  return SkColorSpace::MakeRGB(fn, SkNamedGamut::kSRGB);
}

class SkiaPngContext final : public ProgressiveDecoderContext {
 public:
  explicit SkiaPngContext(ProgressiveDecoder* delegate) : delegate_(delegate) {}
  ~SkiaPngContext() override = default;

  FX_FILESIZE GetAvailInput() const override { return 0; }
  bool Input(RetainPtr<CFX_CodecMemory> codec_memory) override { return false; }

  FXCODEC_STATUS ReadHeader(CFX_DIBAttribute* pAttribute) override;
  FXCODEC_STATUS StartDecode() override;
  FXCODEC_STATUS ContinueDecode() override;
  bool ContinueDecodeInternal(RetainPtr<CFX_CodecMemory> codec_memory);

 private:
  enum class State {
    kNoDecoder,
    kGotDecoder,
    kStartedDecode,
    kFinishedDecoding,
    kError,
  };
  State state_ = State::kNoDecoder;

  UnownedPtr<ProgressiveDecoder> const delegate_;
  std::unique_ptr<SkCodec> decoder_;
  double target_gamma_ = 0.0;
  RetainPtr<CFX_CodecMemory> codec_memory_;
};
  // `ProgressiveDecoder` guarantees that all calls to `ContinueDecode` use the
  // same `codec_memory`.  Therefore `SkiaPngContext` expects that
  // `codec_memory` passed to `CodecMemorySkStream` below remains the right one
  // to use going forward.
FXCODEC_STATUS SkiaPngContext::ReadHeader(CFX_DIBAttribute* pAttribute) {
  if (ContinueDecodeInternal(delegate_->codec_memory_)) {
    while (!delegate_->got_png_metadata_ && delegate_->PngReadMoreData()) {
    }
  }
  return delegate_->got_png_metadata_ ? FXCODEC_STATUS::kFrameReady
                                      : FXCODEC_STATUS::kError;
}

FXCODEC_STATUS SkiaPngContext::StartDecode() {
  CHECK_EQ(delegate_->device_bitmap_->GetFormat(), FXDIB_Format::kBgra);
  CHECK_EQ(delegate_->src_format_, ProgressiveDecoder::FXCodec_Argb);
  decoder_.reset();
  delegate_->codec_memory_->Seek(delegate_->codec_memory_->GetSize());
  delegate_->offset_ = 0;
  return FXCODEC_STATUS::kDecodeToBeContinued;
}

FXCODEC_STATUS SkiaPngContext::ContinueDecode() {
  while (delegate_->status_ == FXCODEC_STATUS::kDecodeToBeContinued) {
    if (!delegate_->PngReadMoreData()) {
      delegate_->status_ = FXCODEC_STATUS::kError;
      break;
    }
  }
  delegate_->device_bitmap_ = nullptr;
  delegate_->file_ = nullptr;
  return delegate_->status_;
}

bool SkiaPngContext::ContinueDecodeInternal(
    RetainPtr<CFX_CodecMemory> codec_memory) {
  if (!codec_memory_) {
    codec_memory_ = codec_memory;
  }
  CHECK_EQ(&*codec_memory_, &*codec_memory);

  switch (state_) {
    case State::kNoDecoder: {
      CHECK(!decoder_);
      auto stream =
          std::make_unique<CodecMemorySkStream>(std::move(codec_memory));
      SkCodec::Result result = SkCodec::kSuccess;
#ifdef PDF_ENABLE_RUST_PNG
      decoder_ = SkPngRustDecoder::Decode(std::move(stream), &result);
#else
      decoder_ = SkPngDecoder::Decode(std::move(stream), &result);
#endif
      switch (result) {
        case SkCodec::kSuccess: {
          SkImageInfo info = decoder_->getInfo();
          if (!delegate_->PngReadHeader(info.width(), info.height(),
                                        &target_gamma_)) {
            decoder_.reset();
            state_ = State::kError;
            return false;
          }
          state_ = State::kGotDecoder;
          break;  // continue decoding
        }
        case SkCodec::kIncompleteInput:
          // Rewind to start from the beginning of input when retrying later.
          // This will also prompt `ProgressiveDecoder::ReadMoreData` to grow
          // the `codec_memory_` as needed.
          codec_memory_->Seek(0);
          return true;  // retry when called later with more data
        default:
          decoder_.reset();
          state_ = State::kError;
          return false;  // fatal error
      }
      break;
    }
    case State::kGotDecoder:
    case State::kStartedDecode:
      break;
    case State::kFinishedDecoding:
    case State::kError:
      NOTREACHED();
  }

  if (state_ == State::kGotDecoder) {
    SkImageInfo dst_info =
        decoder_->getInfo()
            .makeColorSpace(GetTargetColorSpace(target_gamma_))
            .makeColorType(kBGRA_8888_SkColorType);

    pdfium::span<uint8_t> dst_buffer = delegate_->PngAskImageBuf();
    FX_SAFE_SIZE_T row_bytes = dst_buffer.size();
    row_bytes /= dst_info.height();

    SkCodec::Result result = decoder_->startIncrementalDecode(
        dst_info, dst_buffer.data(), row_bytes.ValueOrDie());
    switch (result) {
      case SkCodec::kSuccess:
        state_ = State::kStartedDecode;
        break;  // continue decoding
      case SkCodec::kIncompleteInput:
        return true;  // retry when called later with more data
      default:
        decoder_.reset();
        state_ = State::kError;
        return false;  // fatal error
    }
  }

  CHECK_EQ(state_, State::kStartedDecode);
  SkCodec::Result result = decoder_->incrementalDecode(nullptr);
  switch (result) {
    case SkCodec::kSuccess:
      decoder_.reset();
      delegate_->PngFinishedDecoding();
      state_ = State::kFinishedDecoding;
      return true;  // finished decoding
    case SkCodec::kIncompleteInput:
      return true;  // retry when called later with more data
    default:
      decoder_.reset();
      state_ = State::kError;
      return false;  // fatal error
  }
}

}  // namespace

// static
std::unique_ptr<ProgressiveDecoderContext> SkiaPngDecoder::StartDecode(
    ProgressiveDecoder* delegate) {
  return std::make_unique<SkiaPngContext>(delegate);
}

}  // namespace fxcodec
