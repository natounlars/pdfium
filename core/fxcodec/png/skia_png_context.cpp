// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/png/skia_png_context.h"

#include <utility>

#include "build/build_config.h"
#include "core/fxcodec/codec_memory_sk_stream.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/notreached.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "third_party/skia/include/codec/SkCodec.h"
#include "third_party/skia/include/core/SkColorSpace.h"
#include "third_party/skia/include/core/SkColorType.h"
#include "third_party/skia/include/core/SkImageInfo.h"
#include "third_party/skia/include/core/SkRefCnt.h"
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

}  // namespace

SkiaPngContext::SkiaPngContext(ProgressiveDecoderDelegate* delegate)
    : delegate_(delegate) {}

SkiaPngContext::~SkiaPngContext() = default;

bool SkiaPngContext::ContinueDecode(RetainPtr<CFX_CodecMemory> codec_memory) {
  // `ProgressiveDecoder` guarantees that all calls to `ContinueDecode` use the
  // same `codec_memory`.  Therefore `SkiaPngContext` expects that
  // `codec_memory` passed to `CodecMemorySkStream` below remains the right one
  // to use going forward.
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
#if BUILDFLAG(IS_APPLE)
          target_gamma_ = 1.7;
#else
          target_gamma_ = 2.2;
#endif  // BUILDFLAG(IS_APPLE)
          state_ = State::kGotDecoder;
          if (!bitmap_) {
            return true;
          }
          if (!delegate_->PrepareScanlineResampling(
                  info.width(), info.height(),
                  ProgressiveDecoderDelegate::Format::kArgb)) {
            decoder_.reset();
            state_ = State::kError;
            return false;
          }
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

    pdfium::span<uint8_t> dst_buffer = delegate_->AskImageBuf();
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

FX_FILESIZE SkiaPngContext::GetAvailInput() const {
  return codec_memory_ ? codec_memory_->GetUnconsumedSpan().size() : 0;
}

void SkiaPngContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
  codec_memory_ = std::move(codec_memory);
}

bool SkiaPngContext::DetectImageType(ImageInfo* info,
                                     CFX_DIBAttribute* attribute) {
  DCHECK(info);
  if (ContinueDecode(codec_memory_)) {
    FXCODEC_STATUS status = FXCODEC_STATUS::kError;
    while (!decoder_ && delegate_->ReadMoreData(&status)) {
      if (!ContinueDecode(codec_memory_)) {
        break;
      }
    }
  }
  if (!decoder_) {
    return false;
  }
  SkImageInfo sk_info = decoder_->getInfo();
  if (sk_info.width() == 0 || sk_info.height() == 0) {
    return false;
  }
  info->width = sk_info.width();
  info->height = sk_info.height();
  info->components_count = 4;
  info->bits_per_component = 8;
  info->format = ProgressiveDecoderDelegate::Format::kArgb;
  info->palette = {};
  return true;
}

FXCODEC_STATUS SkiaPngContext::StartDecode(RetainPtr<CFX_DIBitmap> bitmap) {
  decoder_.reset();
  state_ = State::kNoDecoder;
  bitmap_ = std::move(bitmap);
  CHECK_EQ(bitmap_->GetFormat(), FXDIB_Format::kBgra);
  FXCODEC_STATUS status = FXCODEC_STATUS::kDecodeToBeContinued;
  if (!delegate_->ReadMoreData(&status, 0)) {
    return status;
  }
  return FXCODEC_STATUS::kDecodeToBeContinued;
}

FXCODEC_STATUS SkiaPngContext::ContinueDecode() {
  while (state_ != State::kFinishedDecoding) {
    if (!ContinueDecode(codec_memory_)) {
      bitmap_ = nullptr;
      return FXCODEC_STATUS::kError;
    }
    if (state_ == State::kFinishedDecoding) {
      break;
    }
    FXCODEC_STATUS status = FXCODEC_STATUS::kDecodeToBeContinued;
    if (!delegate_->ReadMoreData(&status)) {
      bitmap_ = nullptr;
      return status;
    }
  }
  bitmap_ = nullptr;
  return FXCODEC_STATUS::kDecodeFinished;
}

}  // namespace fxcodec
