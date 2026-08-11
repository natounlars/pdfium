// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/gif/skia_gif_context.h"

#include <utility>

#include "core/fxcodec/codec_memory_sk_stream.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/notreached.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "third_party/skia/include/codec/SkCodec.h"
#include "third_party/skia/include/codec/SkGifDecoder.h"
#include "third_party/skia/include/core/SkColorType.h"
#include "third_party/skia/include/core/SkImageInfo.h"
#include "third_party/skia/include/core/SkStream.h"

namespace fxcodec {

SkiaGifContext::SkiaGifContext(ProgressiveDecoderContextDelegate* delegate)
    : delegate_(delegate) {}

SkiaGifContext::~SkiaGifContext() = default;

bool SkiaGifContext::ContinueDecode(RetainPtr<CFX_CodecMemory> codec_memory) {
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
      decoder_ = SkGifDecoder::Decode(std::move(stream), &result);
      switch (result) {
        case SkCodec::kSuccess: {
          SkImageInfo info = decoder_->getInfo();
          state_ = State::kGotDecoder;
          if (!bitmap_) {
            return true;
          }
          if (!delegate_->PrepareDirectOutput(
                  info.width(), info.height(),
                  ProgressiveDecoderContextDelegate::Format::kArgb)) {
            decoder_.reset();
            state_ = State::kError;
            return false;
          }
          break;
        }
        case SkCodec::kIncompleteInput:
          codec_memory_->Seek(0);
          return true;
        default:
          decoder_.reset();
          state_ = State::kError;
          return false;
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
        decoder_->getInfo().makeColorType(kBGRA_8888_SkColorType);

    pdfium::span<uint8_t> dst_buffer = delegate_->AskImageBuf();
    FX_SAFE_SIZE_T row_bytes = dst_buffer.size();
    row_bytes /= dst_info.height();

    SkCodec::Result result = decoder_->startIncrementalDecode(
        dst_info, dst_buffer.data(), row_bytes.ValueOrDie());
    switch (result) {
      case SkCodec::kSuccess:
        state_ = State::kStartedDecode;
        break;
      case SkCodec::kIncompleteInput:
        return true;
      default:
        decoder_.reset();
        state_ = State::kError;
        return false;
    }
  }

  CHECK_EQ(state_, State::kStartedDecode);
  SkCodec::Result result = decoder_->incrementalDecode(nullptr);
  switch (result) {
    case SkCodec::kSuccess:
      decoder_.reset();
      state_ = State::kFinishedDecoding;
      return true;
    case SkCodec::kIncompleteInput:
      return true;
    default:
      decoder_.reset();
      state_ = State::kError;
      return false;
  }
}

FX_FILESIZE SkiaGifContext::GetAvailInput() const {
  return codec_memory_ ? codec_memory_->GetSize() : 0;
}

void SkiaGifContext::Input(RetainPtr<CFX_CodecMemory> codec_memory) {
  codec_memory_ = std::move(codec_memory);
}

bool SkiaGifContext::DetectImageType(ImageInfo* info,
                                     CFX_DIBAttribute* attribute) {
  DCHECK(info);
  if (ContinueDecode(codec_memory_)) {
    FXCODEC_STATUS status = FXCODEC_STATUS::kError;
    while (!decoder_ && delegate_->ReadMoreData(std::nullopt, &status)) {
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
  info->format = ProgressiveDecoderContextDelegate::Format::kArgb;
  info->palette = {};
  return true;
}

std::pair<FXCODEC_STATUS, size_t> SkiaGifContext::GetFrames() {
  if (!decoder_) {
    return {FXCODEC_STATUS::kError, 0};
  }
  return {FXCODEC_STATUS::kDecodeReady,
          static_cast<size_t>(decoder_->getFrameCount())};
}

FXCODEC_STATUS SkiaGifContext::StartDecode(RetainPtr<CFX_DIBitmap> bitmap) {
  decoder_.reset();
  state_ = State::kNoDecoder;
  bitmap_ = std::move(bitmap);
  CHECK_EQ(bitmap_->GetFormat(), FXDIB_Format::kBgra);
  FXCODEC_STATUS status = FXCODEC_STATUS::kDecodeToBeContinued;
  if (!delegate_->ReadMoreData(0, &status)) {
    return status;
  }
  return FXCODEC_STATUS::kDecodeToBeContinued;
}

FXCODEC_STATUS SkiaGifContext::ContinueDecode() {
  while (state_ != State::kFinishedDecoding) {
    if (!ContinueDecode(codec_memory_)) {
      bitmap_ = nullptr;
      return FXCODEC_STATUS::kError;
    }
    if (state_ == State::kFinishedDecoding) {
      break;
    }
    FXCODEC_STATUS status = FXCODEC_STATUS::kDecodeToBeContinued;
    if (!delegate_->ReadMoreData(std::nullopt, &status)) {
      bitmap_ = nullptr;
      return status;
    }
  }
  bitmap_ = nullptr;
  return FXCODEC_STATUS::kDecodeFinished;
}

}  // namespace fxcodec
