// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_
#define CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_

#include <stdint.h>

#include <memory>

#include "core/fxcodec/bmp/bmp_decoder_delegate.h"

#if !defined(PDF_ENABLE_XFA_BMP)
#error "BMP must be enabled"
#endif

#if !defined(PDF_USE_SKIA)
#error "Skia must be enabled"
#endif

namespace fxcodec {

class ProgressiveDecoderContext;

// BMP decoder that uses Skia's Rust BMP decoder to decode pixels.
class SkiaBmpDecoder {
 public:
  enum class Status : uint8_t { kFail, kSuccess, kContinue };

  static std::unique_ptr<ProgressiveDecoderContext> StartDecode(
      BmpDecoderDelegate* delegate);

  SkiaBmpDecoder() = delete;
  SkiaBmpDecoder(const SkiaBmpDecoder&) = delete;
  SkiaBmpDecoder& operator=(const SkiaBmpDecoder&) = delete;
};

}  // namespace fxcodec

using BmpDecoder = fxcodec::SkiaBmpDecoder;

#endif  // CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_
