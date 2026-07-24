// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_
#define CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_

#include <memory>

#ifndef PDF_ENABLE_XFA_BMP
#error "BMP must be enabled"
#endif

#ifndef PDF_ENABLE_RUST_BMP
#error "Rust BMP must be enabled"
#endif

namespace fxcodec {

class ProgressiveDecoder;
class ProgressiveDecoderContext;

class SkiaBmpDecoder {
 public:
  enum class Status {
    kFail,
    kSuccess,
    kContinue,
  };

  static std::unique_ptr<ProgressiveDecoderContext> StartDecode(
      ProgressiveDecoder* delegate);

  SkiaBmpDecoder() = delete;
  SkiaBmpDecoder(const SkiaBmpDecoder&) = delete;
  SkiaBmpDecoder& operator=(const SkiaBmpDecoder&) = delete;
};

}  // namespace fxcodec

using BmpDecoder = fxcodec::SkiaBmpDecoder;

#endif  // CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_
