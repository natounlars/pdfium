// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_PNG_LIBPNG_PNG_DECODER_H_
#define CORE_FXCODEC_PNG_LIBPNG_PNG_DECODER_H_

#include <memory>

#ifndef PDF_ENABLE_XFA_PNG
#error "PNG must be enabled"
#endif

namespace fxcodec {

class ProgressiveDecoder;
class ProgressiveDecoderContext;

// PNG decoder that uses the `libpng` library to decode pixels.
class LibpngPngDecoder {
 public:
  static std::unique_ptr<ProgressiveDecoderContext> StartDecode(
      ProgressiveDecoder* pDelegate);

  LibpngPngDecoder() = delete;
  LibpngPngDecoder(const LibpngPngDecoder&) = delete;
  LibpngPngDecoder& operator=(const LibpngPngDecoder&) = delete;
};

}  // namespace fxcodec

using PngDecoder = fxcodec::LibpngPngDecoder;

#endif  // CORE_FXCODEC_PNG_LIBPNG_PNG_DECODER_H_
