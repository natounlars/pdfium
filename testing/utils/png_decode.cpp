// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/utils/png_decode.h"

#include <stdlib.h>
#include <string.h>

#include <memory>
#include <string>
#include <vector>

#include "core/fxcrt/check_op.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_memcpy_wrappers.h"
#include "core/fxcrt/notreached.h"

#ifdef PDF_ENABLE_RUST_PNG
#include "core/fxcodec/png/rust_png_ffi.rs.h"
#elif defined(PDF_ENABLE_SKIA)
#include "third_party/skia/include/codec/SkCodec.h"
#include "third_party/skia/include/codec/SkPngDecoder.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "third_party/skia/include/core/SkData.h"
#include "third_party/skia/include/core/SkImageInfo.h"
#else
#ifdef USE_SYSTEM_ZLIB
#include <zlib.h>
#else
#include "third_party/zlib/zlib.h"
#endif

#ifdef USE_SYSTEM_LIBPNG
#include <png.h>
#else
#include "third_party/libpng/png.h"
#endif
#endif  // PDF_ENABLE_RUST_PNG

namespace {

#if defined(PDF_ENABLE_RUST_PNG)

// Direct Rust PNG FFI is used.

#elif defined(PDF_ENABLE_SKIA)

std::vector<uint8_t> DecodeWithSkia(pdfium::span<const uint8_t> input,
                                    bool reverse_byte_order,
                                    int* width,
                                    int* height) {
  sk_sp<SkData> src_data = SkData::MakeWithoutCopy(input.data(), input.size());
  if (!src_data) {
    return {};
  }
  SkCodec::Result result;
  std::unique_ptr<SkCodec> codec =
      SkPngDecoder::Decode(src_data, &result, nullptr);
  if (!codec) {
    return {};
  }
  SkColorType color_type =
      reverse_byte_order ? kBGRA_8888_SkColorType : kRGBA_8888_SkColorType;
  SkImageInfo info = codec->getInfo()
                         .makeColorType(color_type)
                         .makeAlphaType(kUnpremul_SkAlphaType);
  SkBitmap bitmap;
  if (!bitmap.tryAllocPixels(info)) {
    return {};
  }
  result = codec->getPixels(info, bitmap.getPixels(), bitmap.rowBytes());
  if (result != SkCodec::kSuccess) {
    return {};
  }
  *width = bitmap.width();
  *height = bitmap.height();
  size_t size = bitmap.computeByteSize();
  const uint8_t* pixels = static_cast<const uint8_t*>(bitmap.getPixels());
  return std::vector<uint8_t>(pixels, pixels + size);
}

#else

enum ColorFormat {
  FORMAT_RGB,
  FORMAT_BGR,
  FORMAT_RGBA,
  FORMAT_BGRA,
  FORMAT_GRAY,
};

constexpr double kDefaultGamma = 2.2;
constexpr double kMaxGamma = 21474.83;
constexpr double kInverseGamma = 1.0 / kDefaultGamma;

class PngDecoderState {
 public:
  PngDecoderState(ColorFormat ofmt, std::vector<uint8_t>* out)
      : output_format(ofmt), output(out) {}

  const ColorFormat output_format;
  int output_channels = 0;
  bool is_opaque = true;
  std::vector<uint8_t>* const output;
  void (*row_converter)(const uint8_t* in,
                        int w,
                        uint8_t* out,
                        bool* is_opaque) = nullptr;
  int width = 0;
  int height = 0;
  bool done = false;
};

void ConvertBetweenBGRAandRGBA(const uint8_t* input,
                               int pixel_width,
                               uint8_t* output,
                               bool* is_opaque) {
  for (int x = 0; x < pixel_width; x++) {
    UNSAFE_TODO({
      const uint8_t* pixel_in = &input[x * 4];
      uint8_t* pixel_out = &output[x * 4];
      pixel_out[0] = pixel_in[2];
      pixel_out[1] = pixel_in[1];
      pixel_out[2] = pixel_in[0];
      pixel_out[3] = pixel_in[3];
    });
  }
}

void ConvertRGBAtoRGB(const uint8_t* rgba,
                      int pixel_width,
                      uint8_t* rgb,
                      bool* is_opaque) {
  const uint8_t* pixel_in = rgba;
  uint8_t* pixel_out = rgb;
  for (int x = 0; x < pixel_width; x++) {
    UNSAFE_TODO(FXSYS_memcpy(pixel_out, pixel_in, 3));
    UNSAFE_TODO(pixel_in += 4);
    UNSAFE_TODO(pixel_out += 3);
  }
}

void ConvertRGBtoRGBA(const uint8_t* rgb,
                      int pixel_width,
                      uint8_t* rgba,
                      bool* is_opaque) {
  const uint8_t* pixel_in = rgb;
  uint8_t* pixel_out = rgba;
  for (int x = 0; x < pixel_width; x++) {
    UNSAFE_TODO({
      FXSYS_memcpy(pixel_out, pixel_in, 3);
      pixel_out[3] = 0xff;
      pixel_in += 3;
      pixel_out += 4;
    });
  }
}

void ConvertRGBtoBGRA(const uint8_t* rgb,
                      int pixel_width,
                      uint8_t* bgra,
                      bool* is_opaque) {
  for (int x = 0; x < pixel_width; x++) {
    UNSAFE_TODO({
      const uint8_t* pixel_in = &rgb[x * 3];
      uint8_t* pixel_out = &bgra[x * 4];
      pixel_out[0] = pixel_in[2];
      pixel_out[1] = pixel_in[1];
      pixel_out[2] = pixel_in[0];
      pixel_out[3] = 0xff;
    });
  }
}

void DecodeInfoCallback(png_struct* png_ptr, png_info* info_ptr) {
  PngDecoderState* state =
      static_cast<PngDecoderState*>(png_get_progressive_ptr(png_ptr));

  int bit_depth, color_type, interlace_type, compression_type;
  int filter_type, channels;
  png_uint_32 w, h;
  png_get_IHDR(png_ptr, info_ptr, &w, &h, &bit_depth, &color_type,
               &interlace_type, &compression_type, &filter_type);

  unsigned long long total_size =
      static_cast<unsigned long long>(w) * static_cast<unsigned long long>(h);
  if (total_size > ((1 << 29) - 1)) {
    longjmp(png_jmpbuf(png_ptr), 1);
  }
  state->width = static_cast<int>(w);
  state->height = static_cast<int>(h);

  if (color_type == PNG_COLOR_TYPE_PALETTE ||
      (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)) {
    png_set_expand(png_ptr);
  }
  if (png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS)) {
    png_set_expand(png_ptr);
  }
  if (bit_depth == 16) {
    png_set_strip_16(png_ptr);
  }
  if (color_type == PNG_COLOR_TYPE_GRAY ||
      color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
    png_set_gray_to_rgb(png_ptr);
  }

  double gamma;
  if (png_get_gAMA(png_ptr, info_ptr, &gamma)) {
    if (gamma <= 0.0 || gamma > kMaxGamma) {
      gamma = kInverseGamma;
      png_set_gAMA(png_ptr, info_ptr, gamma);
    }
    png_set_gamma(png_ptr, kDefaultGamma, gamma);
  } else {
    png_set_gamma(png_ptr, kDefaultGamma, kInverseGamma);
  }

  if (interlace_type == PNG_INTERLACE_ADAM7) {
    png_set_interlace_handling(png_ptr);
  }

  png_read_update_info(png_ptr, info_ptr);
  channels = png_get_channels(png_ptr, info_ptr);

  if (channels == 3) {
    switch (state->output_format) {
      case FORMAT_RGB:
        state->row_converter = nullptr;
        state->output_channels = 3;
        break;
      case FORMAT_RGBA:
        state->row_converter = &ConvertRGBtoRGBA;
        state->output_channels = 4;
        break;
      case FORMAT_BGRA:
        state->row_converter = &ConvertRGBtoBGRA;
        state->output_channels = 4;
        break;
      case FORMAT_GRAY:
        state->row_converter = nullptr;
        state->output_channels = 1;
        break;
      default:
        NOTREACHED();
    }
  } else if (channels == 4) {
    switch (state->output_format) {
      case FORMAT_RGB:
        state->row_converter = &ConvertRGBAtoRGB;
        state->output_channels = 3;
        break;
      case FORMAT_RGBA:
        state->row_converter = nullptr;
        state->output_channels = 4;
        break;
      case FORMAT_BGRA:
        state->row_converter = &ConvertBetweenBGRAandRGBA;
        state->output_channels = 4;
        break;
      default:
        NOTREACHED();
    }
  } else {
    NOTREACHED();
  }

  state->output->resize(state->width * state->output_channels * state->height);
}

void DecodeRowCallback(png_struct* png_ptr,
                       png_byte* new_row,
                       png_uint_32 row_num,
                       int pass) {
  PngDecoderState* state =
      static_cast<PngDecoderState*>(png_get_progressive_ptr(png_ptr));
  CHECK_LE(static_cast<int>(row_num), state->height);

  uint8_t* base = &state->output->front();
  uint8_t* dest =
      UNSAFE_TODO(&base[state->width * state->output_channels * row_num]);
  if (state->row_converter) {
    state->row_converter(new_row, state->width, dest, &state->is_opaque);
  } else {
    UNSAFE_TODO(
        FXSYS_memcpy(dest, new_row, state->width * state->output_channels));
  }
}

void DecodeEndCallback(png_struct* png_ptr, png_info* info) {
  PngDecoderState* state =
      static_cast<PngDecoderState*>(png_get_progressive_ptr(png_ptr));
  state->done = true;
}

class PngReadStructDestroyer {
 public:
  PngReadStructDestroyer(png_struct** ps, png_info** pi) : ps_(ps), pi_(pi) {}
  ~PngReadStructDestroyer() { png_destroy_read_struct(ps_, pi_, nullptr); }

 private:
  png_struct** ps_;
  png_info** pi_;
};

bool BuildPNGStruct(pdfium::span<const uint8_t> input,
                    png_struct** png_ptr,
                    png_info** info_ptr) {
  if (input.size() < 8) {
    return false;
  }
  if (png_sig_cmp(const_cast<uint8_t*>(input.data()), 0, 8) != 0) {
    return false;
  }
  *png_ptr =
      png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
  if (!*png_ptr) {
    return false;
  }
  *info_ptr = png_create_info_struct(*png_ptr);
  if (!*info_ptr) {
    png_destroy_read_struct(png_ptr, nullptr, nullptr);
    return false;
  }
  return true;
}

std::vector<uint8_t> DecodeWithLibpng(pdfium::span<const uint8_t> input,
                                      ColorFormat format,
                                      int* w,
                                      int* h) {
  std::vector<uint8_t> output;
  png_struct* png_ptr = nullptr;
  png_info* info_ptr = nullptr;
  if (!BuildPNGStruct(input, &png_ptr, &info_ptr)) {
    return output;
  }

  PngReadStructDestroyer destroyer(&png_ptr, &info_ptr);
  if (setjmp(png_jmpbuf(png_ptr))) {
    return output;
  }

  PngDecoderState state(format, &output);
  png_set_progressive_read_fn(png_ptr, &state, &DecodeInfoCallback,
                              &DecodeRowCallback, &DecodeEndCallback);
  png_process_data(png_ptr, info_ptr, const_cast<uint8_t*>(input.data()),
                   input.size());

  if (!state.done) {
    output.clear();
    return output;
  }

  *w = state.width;
  *h = state.height;
  return output;
}

#endif  // PDF_ENABLE_RUST_PNG

}  // namespace

std::vector<uint8_t> DecodePng(pdfium::span<const uint8_t> input,
                               bool reverse_byte_order,
                               int* width,
                               int* height) {
#ifdef PDF_ENABLE_RUST_PNG
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  fxcodec::rust_png::PngHeaderInfo header_info;
  if (!fxcodec::rust_png::read_png_info(rust_input, header_info)) {
    return {};
  }
  std::vector<uint8_t> output(header_info.width * header_info.height * 4);
  rust::Slice<uint8_t> rust_dst{output.data(), output.size()};
  if (!fxcodec::rust_png::decode_png_to_buf(
          rust_input, rust_dst, header_info.width * 4, reverse_byte_order)) {
    return {};
  }
  *width = static_cast<int>(header_info.width);
  *height = static_cast<int>(header_info.height);
  return output;
#elif defined(PDF_ENABLE_SKIA)
  return DecodeWithSkia(input, reverse_byte_order, width, height);
#else
  return DecodeWithLibpng(input, reverse_byte_order ? FORMAT_BGRA : FORMAT_RGBA,
                          width, height);
#endif
}
