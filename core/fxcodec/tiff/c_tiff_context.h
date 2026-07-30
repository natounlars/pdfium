// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_TIFF_C_TIFF_CONTEXT_H_
#define CORE_FXCODEC_TIFF_C_TIFF_CONTEXT_H_

#include <stdint.h>

#include <memory>

#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcrt/retain_ptr.h"

#ifndef PDF_ENABLE_XFA_TIFF
#error "TIFF must be enabled"
#endif

class CFX_DIBitmap;
class IFX_SeekableReadStream;
struct tiff;
typedef struct tiff TIFF;

namespace fxcodec {

class CTiffContext final : public ProgressiveDecoderContext {
 public:
  static std::unique_ptr<ProgressiveDecoderContext> Create(
      const RetainPtr<IFX_SeekableReadStream>& file_ptr);

  CTiffContext();
  ~CTiffContext() override;

  Status ReadHeaderMetadata(ImageHeaderMetadata* metadata) override;
  bool DecodeBitmap(RetainPtr<CFX_DIBitmap> bitmap) override;

  bool InitDecoder(const RetainPtr<IFX_SeekableReadStream>& file_ptr);

  RetainPtr<IFX_SeekableReadStream> io_in() const { return io_in_; }
  uint32_t offset() const { return offset_; }
  void set_offset(uint32_t offset) { offset_ = offset; }

 private:
  struct TiffDeleter {
    void operator()(TIFF* context);
  };

  RetainPtr<IFX_SeekableReadStream> io_in_;
  uint32_t offset_ = 0;
  std::unique_ptr<TIFF, TiffDeleter> tif_ctx_;
};

}  // namespace fxcodec

using fxcodec::CTiffContext;

#endif  // CORE_FXCODEC_TIFF_C_TIFF_CONTEXT_H_
