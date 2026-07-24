// Copyright 2020 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_JPEG_JPEG_PROGRESSIVE_DECODER_H_
#define CORE_FXCODEC_JPEG_JPEG_PROGRESSIVE_DECODER_H_

#include <memory>

namespace fxcodec {

class ProgressiveDecoder;
class ProgressiveDecoderContext;

class JpegProgressiveDecoder {
 public:
  static std::unique_ptr<ProgressiveDecoderContext> Start(
      ProgressiveDecoder* delegate);

  // Result codes for ReadHeader()/ReadScanline():
  static constexpr int kFatal = -1;
  static constexpr int kOk = 0;
  static constexpr int kError = 1;
  static constexpr int kNeedsMoreInput = 2;

  // Only `static` methods.
  JpegProgressiveDecoder() = delete;
  JpegProgressiveDecoder(const JpegProgressiveDecoder&) = delete;
  JpegProgressiveDecoder& operator=(const JpegProgressiveDecoder&) = delete;
};

}  // namespace fxcodec

using JpegProgressiveDecoder = fxcodec::JpegProgressiveDecoder;

#endif  // CORE_FXCODEC_JPEG_JPEG_PROGRESSIVE_DECODER_H_
