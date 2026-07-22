// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/png/libpng_png_decoder.h"

#include <setjmp.h>
#include <stddef.h>
#include <string.h>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec.h"
#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcodec/png/png_decoder_delegate.h"
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/unowned_ptr.h"

#ifdef USE_SYSTEM_LIBPNG
#include <png.h>
#else
#include "third_party/libpng/png.h"
#endif

#ifdef PDF_ENABLE_RUST_PNG
#error "If Rust PNG is enabled, then `libpng` should not be used."
#endif

namespace {

constexpr size_t kPngErrorSize = 256;

}  // namespace

namespace fxcodec {

class PngBackend final : public ProgressiveDecoderContext {
 public:
  explicit PngBackend(PngDecoderDelegate* pDelegate);
  ~PngBackend() override;

  png_structp png_ = nullptr;
  png_infop info_ = nullptr;
  UnownedPtr<PngDecoderDelegate> const delegate_;
  char last_error_[kPngErrorSize] = {};
  png_uint_32 height_ = 0;
  int number_of_passes_ = 0;
};

}  // namespace fxcodec

extern "C" {

void _png_error_data(png_structp png_ptr, png_const_charp error_msg) {
  if (png_get_error_ptr(png_ptr)) {
    UNSAFE_TODO(strncpy(static_cast<char*>(png_get_error_ptr(png_ptr)),
                        error_msg, kPngErrorSize - 1));
  }

  longjmp(png_jmpbuf(png_ptr), 1);
}

void _png_warning_data(png_structp png_ptr, png_const_charp error_msg) {}

void _png_get_header_func(png_structp png_ptr, png_infop info_ptr) {
  auto* context =
      reinterpret_cast<fxcodec::PngBackend*>(png_get_progressive_ptr(png_ptr));
  if (!context) {
    return;
  }

  png_uint_32 width = 0;
  png_uint_32 height = 0;
  int bits_per_component = 0;
  int color_type = 0;
  int interlace_type = 0;
  png_get_IHDR(png_ptr, info_ptr, &width, &height, &bits_per_component,
               &color_type, &interlace_type, nullptr, nullptr);

  double gamma = 1.0;
  if (!png_get_gAMA(png_ptr, info_ptr, &gamma)) {
    gamma = 1.0;
  }

  context->number_of_passes_ = png_set_interlace_handling(png_ptr);
  context->height_ = height;

  DCHECK(context->delegate_);
  if (!context->delegate_->PngReadHeader(width, height, &gamma)) {
    png_error(context->png_, "Read Header Callback Error");
  }
}

void _png_get_row_func(png_structp png_ptr,
                       png_bytep new_row,
                       png_uint_32 row_num,
                       int pass) {
  if (!new_row) {
    return;
  }

  auto* context =
      reinterpret_cast<fxcodec::PngBackend*>(png_get_progressive_ptr(png_ptr));
  if (!context) {
    return;
  }

  DCHECK(context->delegate_);
  pdfium::span<uint8_t> src_span =
      context->delegate_->PngAskScanlineBuf(row_num);
  if (!src_span.empty()) {
    png_progressive_combine_row(png_ptr, src_span.data(), new_row);
  }
  if ((pass == (context->number_of_passes_ - 1)) &&
      (row_num == (context->height_ - 1))) {
    context->delegate_->PngFinishedDecoding();
  }
}

void _png_get_end_func(png_structp png_ptr, png_infop info_ptr) {}

bool _png_set_read_and_error_fns(png_structp png_ptr,
                                 fxcodec::PngBackend* context,
                                 char* error_buf) {
  if (setjmp(png_jmpbuf(png_ptr))) {
    return false;
  }
  png_set_progressive_read_fn(png_ptr, context, _png_get_header_func,
                              _png_get_row_func, _png_get_end_func);
  png_set_error_fn(png_ptr, error_buf, _png_error_data, _png_warning_data);
  return true;
}

bool _png_continue_decode(png_structp png_ptr,
                          png_infop info_ptr,
                          const uint8_t* buffer,
                          size_t size) {
  if (setjmp(png_jmpbuf(png_ptr))) {
    return false;
  }
  png_process_data(png_ptr, info_ptr, (png_bytep)buffer, size);
  return true;
}

}  // extern "C"

namespace fxcodec {

PngBackend::PngBackend(PngDecoderDelegate* pDelegate) : delegate_(pDelegate) {}

PngBackend::~PngBackend() {
  png_destroy_read_struct(png_ ? &png_ : nullptr, info_ ? &info_ : nullptr,
                          nullptr);
}

// static
std::unique_ptr<ProgressiveDecoderContext> LibpngPngDecoder::StartDecode(
    PngDecoderDelegate* pDelegate) {
  auto p = std::make_unique<PngBackend>(pDelegate);
  p->png_ =
      png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
  if (!p->png_) {
    return nullptr;
  }
  p->info_ = png_create_info_struct(p->png_);
  if (!p->info_) {
    return nullptr;
  }
  if (!_png_set_read_and_error_fns(p->png_, p.get(), p->last_error_)) {
    return nullptr;
  }
  return p;
}

// static
bool LibpngPngDecoder::ContinueDecode(ProgressiveDecoderContext* context,
                                      RetainPtr<CFX_CodecMemory> codec_memory) {
  auto* ctx = static_cast<PngBackend*>(context);
  pdfium::span<uint8_t> src_buf = codec_memory->GetUnconsumedSpan();
  bool result = _png_continue_decode(ctx->png_, ctx->info_, src_buf.data(),
                                     src_buf.size());

  // `libpng` always consumes all the data from `src_buf`, so
  // advance/seek `codec_memory` to the end of the buffer.
  codec_memory->Seek(codec_memory->GetSize());
  CHECK(codec_memory->GetUnconsumedSpan().empty());

  return result;
}

}  // namespace fxcodec
