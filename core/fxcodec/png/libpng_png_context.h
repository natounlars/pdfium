// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_PNG_LIBPNG_PNG_CONTEXT_H_
#define CORE_FXCODEC_PNG_LIBPNG_PNG_CONTEXT_H_

#include <stdint.h>

#include <memory>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/unowned_ptr.h"
#include "core/fxcrt/unowned_ptr_exclusion.h"
#include "core/fxge/dib/cfx_dibitmap.h"

struct png_info_def;
struct png_struct_def;

extern "C" {
void _png_get_header_func(png_struct_def* png_ptr, png_info_def* info_ptr);
void _png_get_row_func(png_struct_def* png_ptr,
                       uint8_t* new_row,
                       uint32_t row_num,
                       int pass);
}  // extern "C"

namespace fxcodec {

class ProgressiveDecoderContextDelegate;

class LibpngPngContext final : public ProgressiveDecoderContext {
 public:
  static constexpr size_t kPngErrorSize = 256;

  static std::unique_ptr<LibpngPngContext> Create(
      ProgressiveDecoderContextDelegate* delegate);
  ~LibpngPngContext() override;

  // ProgressiveDecoderContext:
  void Input(RetainPtr<CFX_CodecMemory> codec_memory) override;
  bool DetectImageType(ImageInfo* info, CFX_DIBAttribute* attribute) override;
  FXCODEC_STATUS StartDecode(RetainPtr<CFX_DIBitmap> bitmap) override;
  FXCODEC_STATUS ContinueDecode() override;

 private:
  friend void ::_png_get_header_func(png_struct_def* png_ptr,
                                     png_info_def* info_ptr);
  friend void ::_png_get_row_func(png_struct_def* png_ptr,
                                  uint8_t* new_row,
                                  uint32_t row_num,
                                  int pass);

  explicit LibpngPngContext(ProgressiveDecoderContextDelegate* delegate);

  bool ProcessData(RetainPtr<CFX_CodecMemory> codec_memory);

  UNOWNED_PTR_EXCLUSION png_struct_def* png_ = nullptr;
  UNOWNED_PTR_EXCLUSION png_info_def* info_ = nullptr;
  UnownedPtr<ProgressiveDecoderContextDelegate> const delegate_;
  RetainPtr<CFX_DIBitmap> bitmap_;
  RetainPtr<CFX_CodecMemory> codec_memory_;
  char last_error_[kPngErrorSize] = {};
  uint32_t width_ = 0;
  uint32_t height_ = 0;
  int number_of_passes_ = 0;
  bool finished_ = false;
};

}  // namespace fxcodec

#endif  // CORE_FXCODEC_PNG_LIBPNG_PNG_CONTEXT_H_
