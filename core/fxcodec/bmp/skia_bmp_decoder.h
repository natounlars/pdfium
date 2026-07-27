// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_
#define CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_

#include <stdint.h>

#include <vector>

#include "core/fxcodec/bmp/bmp_decoder_delegate.h"
#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcrt/fx_types.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxcrt/unowned_ptr.h"
#include "core/fxge/dib/fx_dib.h"

#if !defined(PDF_ENABLE_XFA_BMP)
#error "BMP must be enabled"
#endif

#if !defined(PDF_USE_SKIA)
#error "Skia must be enabled"
#endif

class SkCodec;

namespace fxcodec {

class CFX_DIBAttribute;

class SkiaBmpContext final : public ProgressiveDecoderContext {
 public:
  explicit SkiaBmpContext(BmpDecoderDelegate* delegate);
  ~SkiaBmpContext() override;

  FX_FILESIZE GetAvailInput() const override;
  bool Input(RetainPtr<CFX_CodecMemory> codec_memory) override;
  Status DecodeImage(size_t frame_index = 0) override;

  Status ReadHeader(int32_t* width,
                    int32_t* height,
                    bool* tb_flag,
                    int32_t* components,
                    pdfium::span<const FX_ARGB>* palette,
                    CFX_DIBAttribute* attribute);

  void SetCodecMemory(RetainPtr<CFX_CodecMemory> codec_memory);

 private:
  bool ValidatePaletteIndices();
  Status StartIncrementalDecode();
  void Forward3ComponentRow(uint32_t dest_row,
                            pdfium::span<const uint8_t> src_row,
                            pdfium::span<uint8_t> row_buffer,
                            int width);

  UnownedPtr<BmpDecoderDelegate> const delegate_;
  std::unique_ptr<SkCodec> decoder_;
  RetainPtr<CFX_CodecMemory> codec_memory_;
  std::vector<uint8_t> decoded_image_buf_;
  int rows_forwarded_ = 0;
  int components_ = 3;
  uint32_t bpp_ = 24;
  uint32_t bi_size_ = 40;
  uint32_t bi_compression_ = 0;
  uint32_t bi_clr_used_ = 0;
  bool top_down_ = false;
  bool header_read_ = false;
  bool decode_started_ = false;
};

}  // namespace fxcodec

#endif  // CORE_FXCODEC_BMP_SKIA_BMP_DECODER_H_
