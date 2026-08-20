// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_JPEG_RUST_JPEG_CONTEXT_H_
#define CORE_FXCODEC_JPEG_RUST_JPEG_CONTEXT_H_

#include <memory>

#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/unowned_ptr.h"

class CFX_DIBitmap;

namespace fxcodec {

class ProgressiveDecoderContextDelegate;

class RustJpegContext final : public ProgressiveDecoderContext {
 public:
  explicit RustJpegContext(ProgressiveDecoderContextDelegate* delegate);
  ~RustJpegContext() override;

  bool ReadHeader(RetainPtr<CFX_CodecMemory> codec_memory);
  bool ProcessData(RetainPtr<CFX_CodecMemory> codec_memory);

  // ProgressiveDecoderContext:
  void Input(RetainPtr<CFX_CodecMemory> codec_memory) override;

  FXCODEC_STATUS StartDecode(RetainPtr<CFX_DIBitmap> bitmap);
  FXCODEC_STATUS ContinueDecode();

 private:
  enum class State {
    kNoDecoder,
    kGotHeader,
    kFinishedDecoding,
    kError,
  };

  UnownedPtr<ProgressiveDecoderContextDelegate> const delegate_;
  RetainPtr<CFX_CodecMemory> codec_memory_;
  RetainPtr<CFX_DIBitmap> bitmap_;
  State state_ = State::kNoDecoder;
  uint32_t width_ = 0;
  uint32_t height_ = 0;
  int num_components_ = 0;
};

}  // namespace fxcodec

#endif  // CORE_FXCODEC_JPEG_RUST_JPEG_CONTEXT_H_
