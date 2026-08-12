// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_JPEG_SKIA_JPEG_CONTEXT_H_
#define CORE_FXCODEC_JPEG_SKIA_JPEG_CONTEXT_H_

#include <memory>
#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcodec/progressive_decoder_context_delegate.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/unowned_ptr.h"
#include "core/fxge/dib/cfx_dibitmap.h"

class SkCodec;

namespace fxcodec {

class SkiaJpegContext final : public ProgressiveDecoderContext {
 public:
  explicit SkiaJpegContext(ProgressiveDecoderContextDelegate* delegate);
  ~SkiaJpegContext() override;

  // ProgressiveDecoderContext:
  FX_FILESIZE GetAvailInput() const override;
  void Input(RetainPtr<CFX_CodecMemory> codec_memory) override;
  bool DetectImageType(ImageInfo* info, CFX_DIBAttribute* attribute) override;
  FXCODEC_STATUS StartDecode(RetainPtr<CFX_DIBitmap> bitmap) override;
  FXCODEC_STATUS ContinueDecode() override;

  bool ContinueDecode(RetainPtr<CFX_CodecMemory> codec_memory);

 private:
  enum class State {
    kNoDecoder,
    kGotDecoder,
    kStartedDecode,
    kFinishedDecoding,
    kError,
  };
  State state_ = State::kNoDecoder;

  UnownedPtr<ProgressiveDecoderContextDelegate> const delegate_;
  RetainPtr<CFX_DIBitmap> bitmap_;
  std::unique_ptr<SkCodec> decoder_;
  RetainPtr<CFX_CodecMemory> codec_memory_;
};

}  // namespace fxcodec

#endif  // CORE_FXCODEC_JPEG_SKIA_JPEG_CONTEXT_H_
