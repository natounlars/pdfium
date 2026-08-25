// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/utils/png_encode.h"

#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_memcpy_wrappers.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/notreached.h"
#include "core/fxcrt/numerics/safe_conversions.h"
#include "public/fpdfview.h"

#ifdef PDF_ENABLE_RUST_PNG
#include "core/fxcodec/png/rust_png_ffi.rs.h"
#elif defined(PDF_ENABLE_SKIA)
#include "core/fxcrt/numerics/checked_math.h"
#include "core/fxcrt/span_util.h"
#include "third_party/skia/include/core/SkAlphaType.h"
#include "third_party/skia/include/core/SkColorSpace.h"
#include "third_party/skia/include/core/SkColorType.h"
#include "third_party/skia/include/core/SkImageInfo.h"
#include "third_party/skia/include/core/SkPixmap.h"
#include "third_party/skia/include/core/SkStream.h"
#include "third_party/skia/include/encode/SkPngEncoder.h"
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

std::vector<uint8_t> ConvertToStraightAlpha(pdfium::span<const uint8_t> input,
                                            int width,
                                            int height,
                                            int row_byte_width) {
  SkImageInfo premul_alpha_image_info = SkImageInfo::Make(
      width, height, kBGRA_8888_SkColorType, kPremul_SkAlphaType);
  SkPixmap src_pixmap(premul_alpha_image_info, input.data(), row_byte_width);

  std::vector<uint8_t> result(input.size());
  SkImageInfo straight_alpha_image_info = SkImageInfo::Make(
      width, height, kBGRA_8888_SkColorType, kUnpremul_SkAlphaType);
  SkPixmap dst_pixmap(straight_alpha_image_info, result.data(), row_byte_width);

  CHECK(src_pixmap.readPixels(dst_pixmap));
  return result;
}

std::vector<uint8_t> EncodeWithSkia(pdfium::span<const uint8_t> input,
                                    SkColorType color,
                                    SkAlphaType alpha,
                                    int width,
                                    int height,
                                    size_t row_byte_width) {
  SkImageInfo info =
      SkImageInfo::Make(width, height, color, alpha, SkColorSpace::MakeSRGB());
  CHECK_NE(info.minRowBytes(), 0);
  CHECK_LE(info.minRowBytes(), row_byte_width);
  CHECK_NE(info.computeMinByteSize(), 0);
  CHECK_LE(info.computeMinByteSize(), input.size());
  SkPixmap pixmap(info, input.data(), row_byte_width);

  SkDynamicMemoryWStream output;
  bool success = SkPngEncoder::Encode(&output, pixmap, {});
  if (!success) {
    return {};
  }
  return output.detachAsVector();
}

#else

enum ColorFormat {
  FORMAT_RGB,
  FORMAT_BGR,
  FORMAT_RGBA,
  FORMAT_BGRA,
  FORMAT_GRAY,
};

struct PngEncoderState {
  explicit PngEncoderState(std::vector<uint8_t>* o) : out(o) {}
  std::vector<uint8_t>* out;
};

void EncoderWriteCallback(png_structp png, png_bytep data, png_size_t size) {
  PngEncoderState* state = static_cast<PngEncoderState*>(png_get_io_ptr(png));
  size_t old_size = state->out->size();
  state->out->resize(old_size + size);
  UNSAFE_TODO(FXSYS_memcpy(&(*state->out)[old_size], data, size));
}

void FakeFlushCallback(png_structp png) {}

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

void ConvertBGRtoRGB(const uint8_t* bgr,
                     int pixel_width,
                     uint8_t* rgb,
                     bool* is_opaque) {
  for (int x = 0; x < pixel_width; x++) {
    UNSAFE_TODO({
      const uint8_t* pixel_in = &bgr[x * 3];
      uint8_t* pixel_out = &rgb[x * 3];
      pixel_out[0] = pixel_in[2];
      pixel_out[1] = pixel_in[1];
      pixel_out[2] = pixel_in[0];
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

void ConvertBGRAtoRGB(const uint8_t* bgra,
                      int pixel_width,
                      uint8_t* rgb,
                      bool* is_opaque) {
  for (int x = 0; x < pixel_width; x++) {
    UNSAFE_TODO({
      const uint8_t* pixel_in = &bgra[x * 4];
      uint8_t* pixel_out = &rgb[x * 3];
      pixel_out[0] = pixel_in[2];
      pixel_out[1] = pixel_in[1];
      pixel_out[2] = pixel_in[0];
    });
  }
}

typedef void (*FormatConverter)(const uint8_t* in,
                                int w,
                                uint8_t* out,
                                bool* is_opaque);

bool DoLibpngWrite(png_struct* png_ptr,
                   png_info* info_ptr,
                   PngEncoderState* state,
                   int width,
                   int height,
                   int row_byte_width,
                   pdfium::span<const uint8_t> input,
                   int compression_level,
                   int png_output_color_type,
                   int output_color_components,
                   FormatConverter converter) {
  uint8_t* row_buffer = nullptr;

  if (setjmp(png_jmpbuf(png_ptr))) {
    delete[] row_buffer;
    return false;
  }

  png_set_compression_level(png_ptr, compression_level);
  png_set_write_fn(png_ptr, state, EncoderWriteCallback, FakeFlushCallback);
  png_set_IHDR(png_ptr, info_ptr, width, height, 8, png_output_color_type,
               PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT,
               PNG_FILTER_TYPE_DEFAULT);
  png_write_info(png_ptr, info_ptr);

  if (!converter) {
    for (int y = 0; y < height; y++) {
      png_write_row(png_ptr, const_cast<uint8_t*>(&input[y * row_byte_width]));
    }
  } else {
    row_buffer = new uint8_t[width * output_color_components];
    for (int y = 0; y < height; y++) {
      converter(&input[y * row_byte_width], width, row_buffer, nullptr);
      png_write_row(png_ptr, row_buffer);
    }
    delete[] row_buffer;
  }

  png_write_end(png_ptr, info_ptr);
  return true;
}

std::vector<uint8_t> EncodeWithLibpng(pdfium::span<const uint8_t> input,
                                      ColorFormat format,
                                      const int width,
                                      const int height,
                                      int row_byte_width,
                                      bool discard_transparency) {
  std::vector<uint8_t> output;
  FormatConverter converter = nullptr;
  int input_color_components;
  int output_color_components;
  int png_output_color_type;

  switch (format) {
    case FORMAT_BGR:
      converter = ConvertBGRtoRGB;
      [[fallthrough]];
    case FORMAT_RGB:
      input_color_components = 3;
      output_color_components = 3;
      png_output_color_type = PNG_COLOR_TYPE_RGB;
      break;
    case FORMAT_RGBA:
      input_color_components = 4;
      if (discard_transparency) {
        output_color_components = 3;
        png_output_color_type = PNG_COLOR_TYPE_RGB;
        converter = ConvertRGBAtoRGB;
      } else {
        output_color_components = 4;
        png_output_color_type = PNG_COLOR_TYPE_RGB_ALPHA;
        converter = nullptr;
      }
      break;
    case FORMAT_BGRA:
      input_color_components = 4;
      if (discard_transparency) {
        output_color_components = 3;
        png_output_color_type = PNG_COLOR_TYPE_RGB;
        converter = ConvertBGRAtoRGB;
      } else {
        output_color_components = 4;
        png_output_color_type = PNG_COLOR_TYPE_RGB_ALPHA;
        converter = ConvertBetweenBGRAandRGBA;
      }
      break;
    case FORMAT_GRAY:
      input_color_components = 1;
      output_color_components = 1;
      png_output_color_type = PNG_COLOR_TYPE_GRAY;
      break;
  }

  if (row_byte_width < input_color_components * width) {
    return output;
  }

  png_struct* png_ptr =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
  if (!png_ptr) {
    return output;
  }
  png_info* info_ptr = png_create_info_struct(png_ptr);
  if (!info_ptr) {
    png_destroy_write_struct(&png_ptr, nullptr);
    return output;
  }

  PngEncoderState state(&output);
  bool success =
      DoLibpngWrite(png_ptr, info_ptr, &state, width, height, row_byte_width,
                    input, Z_DEFAULT_COMPRESSION, png_output_color_type,
                    output_color_components, converter);
  png_destroy_write_struct(&png_ptr, &info_ptr);

  if (!success) {
    output.clear();
  }
  return output;
}

#endif  // PDF_ENABLE_RUST_PNG

}  // namespace

std::vector<uint8_t> EncodeBGRPng(pdfium::span<const uint8_t> input,
                                  int width,
                                  int height,
                                  int row_byte_width) {
#if defined(PDF_ENABLE_RUST_PNG)
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  rust::Vec<uint8_t> rust_output = fxcodec::rust_png::encode_png(
      rust_input, static_cast<uint32_t>(width), static_cast<uint32_t>(height),
      static_cast<size_t>(row_byte_width), fxcodec::rust_png::ColorFormat::Bgr);
  return std::vector<uint8_t>(rust_output.begin(), rust_output.end());
#elif defined(PDF_ENABLE_SKIA)
  size_t row_byte_width_as_size_t =
      pdfium::checked_cast<size_t>(row_byte_width);
  FX_SAFE_SIZE_T expected_minimum_row_byte_width = 3;
  expected_minimum_row_byte_width *= width;
  CHECK_LE(expected_minimum_row_byte_width.ValueOrDie(),
           row_byte_width_as_size_t);

  FX_SAFE_SIZE_T expected_minimum_input_size = row_byte_width_as_size_t;
  expected_minimum_input_size *= height;
  CHECK_LE(expected_minimum_input_size.ValueOrDie(), input.size());

  SkImageInfo intermediate_bgra_info =
      SkImageInfo::Make(width, height, kBGRA_8888_SkColorType,
                        kOpaque_SkAlphaType, SkColorSpace::MakeSRGB());
  size_t intermediate_bgra_row_byte_width =
      intermediate_bgra_info.minRowBytes();
  CHECK_NE(0, intermediate_bgra_row_byte_width);
  std::vector<uint8_t> intermediate_bgra_buf;
  intermediate_bgra_buf.resize(intermediate_bgra_info.computeMinByteSize());
  CHECK_NE(0, intermediate_bgra_buf.size());
  {
    pdfium::span<const uint8_t> src = input;
    pdfium::span<uint8_t> dst = intermediate_bgra_buf;
    size_t height_as_size_t = pdfium::checked_cast<size_t>(height);
    size_t width_as_size_t = pdfium::checked_cast<size_t>(width);
    for (size_t y = 0; y < height_as_size_t; y++) {
      for (size_t x = 0; x < width_as_size_t; x++) {
        pdfium::span<uint8_t> dst_pixel = dst.subspan(x * 4u).first(4u);
        pdfium::span<const uint8_t> src_pixel = src.subspan(x * 3u).first(3u);
        fxcrt::spancpy(dst_pixel.first(3u), src_pixel);
        dst_pixel[3] = 0xFF;
      }
      src = src.subspan(row_byte_width_as_size_t);
      dst = dst.subspan(intermediate_bgra_row_byte_width);
    }
  }

  return EncodeWithSkia(intermediate_bgra_buf, kBGRA_8888_SkColorType,
                        kOpaque_SkAlphaType, width, height,
                        intermediate_bgra_row_byte_width);
#else
  return EncodeWithLibpng(input, FORMAT_BGR, width, height, row_byte_width,
                          /*discard_transparency=*/false);
#endif
}

std::vector<uint8_t> EncodeRGBAPng(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width) {
#if defined(PDF_ENABLE_RUST_PNG)
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  rust::Vec<uint8_t> rust_output = fxcodec::rust_png::encode_png(
      rust_input, static_cast<uint32_t>(width), static_cast<uint32_t>(height),
      static_cast<size_t>(row_byte_width),
      fxcodec::rust_png::ColorFormat::Rgba);
  return std::vector<uint8_t>(rust_output.begin(), rust_output.end());
#elif defined(PDF_ENABLE_SKIA)
  return EncodeWithSkia(input, kRGBA_8888_SkColorType, kUnpremul_SkAlphaType,
                        width, height,
                        pdfium::checked_cast<size_t>(row_byte_width));
#else
  return EncodeWithLibpng(input, FORMAT_RGBA, width, height, row_byte_width,
                          /*discard_transparency=*/false);
#endif
}

std::vector<uint8_t> EncodeBGRAPng(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width,
                                   bool discard_transparency) {
#if defined(PDF_ENABLE_RUST_PNG)
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  rust::Vec<uint8_t> rust_output = fxcodec::rust_png::encode_png(
      rust_input, static_cast<uint32_t>(width), static_cast<uint32_t>(height),
      static_cast<size_t>(row_byte_width),
      discard_transparency
          ? fxcodec::rust_png::ColorFormat::BgraDiscardTransparency
          : fxcodec::rust_png::ColorFormat::Bgra);
  return std::vector<uint8_t>(rust_output.begin(), rust_output.end());
#elif defined(PDF_ENABLE_SKIA)
  return EncodeWithSkia(
      input, kBGRA_8888_SkColorType,
      discard_transparency ? kOpaque_SkAlphaType : kUnpremul_SkAlphaType, width,
      height, pdfium::checked_cast<size_t>(row_byte_width));
#else
  return EncodeWithLibpng(input, FORMAT_BGRA, width, height, row_byte_width,
                          discard_transparency);
#endif
}

std::vector<uint8_t> EncodeGrayPng(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width) {
#if defined(PDF_ENABLE_RUST_PNG)
  rust::Slice<const uint8_t> rust_input{input.data(), input.size()};
  rust::Vec<uint8_t> rust_output = fxcodec::rust_png::encode_png(
      rust_input, static_cast<uint32_t>(width), static_cast<uint32_t>(height),
      static_cast<size_t>(row_byte_width),
      fxcodec::rust_png::ColorFormat::Gray);
  return std::vector<uint8_t>(rust_output.begin(), rust_output.end());
#elif defined(PDF_ENABLE_SKIA)
  return EncodeWithSkia(input, kGray_8_SkColorType, kOpaque_SkAlphaType, width,
                        height, pdfium::checked_cast<size_t>(row_byte_width));
#else
  return EncodeWithLibpng(input, FORMAT_GRAY, width, height, row_byte_width,
                          /*discard_transparency=*/false);
#endif
}

std::vector<uint8_t> EncodePng(pdfium::span<const uint8_t> input,
                               int width,
                               int height,
                               int stride,
                               int format) {
  std::vector<uint8_t> png;
  switch (format) {
    case FPDFBitmap_Unknown:
      break;
    case FPDFBitmap_Gray:
      png = EncodeGrayPng(input, width, height, stride);
      break;
    case FPDFBitmap_BGR:
      png = EncodeBGRPng(input, width, height, stride);
      break;
    case FPDFBitmap_BGRx:
      png = EncodeBGRAPng(input, width, height, stride,
                          /*discard_transparency=*/true);
      break;
    case FPDFBitmap_BGRA:
      png = EncodeBGRAPng(input, width, height, stride,
                          /*discard_transparency=*/false);
      break;
#if !defined(PDF_ENABLE_RUST_PNG) && defined(PDF_ENABLE_SKIA)
    case FPDFBitmap_BGRA_Premul: {
      std::vector<uint8_t> input_with_straight_alpha =
          ConvertToStraightAlpha(input, width, height, stride);
      png = EncodeBGRAPng(input_with_straight_alpha, width, height, stride,
                          /*discard_transparency=*/false);
      break;
    }
#endif
    default:
      NOTREACHED();
  }
  return png;
}

std::vector<uint8_t> EncodePng(FPDF_BITMAP bitmap) {
  const int stride = FPDFBitmap_GetStride(bitmap);
  const int width = FPDFBitmap_GetWidth(bitmap);
  const int height = FPDFBitmap_GetHeight(bitmap);
  CHECK_GE(stride, 0);
  CHECK_GE(width, 0);
  CHECK_GE(height, 0);
  FX_SAFE_FILESIZE size = stride;
  size *= height;
  auto input = UNSAFE_TODO(
      pdfium::span(static_cast<const uint8_t*>(FPDFBitmap_GetBuffer(bitmap)),
                   pdfium::ValueOrDieForType<size_t>(size)));

  return EncodePng(input, width, height, stride, FPDFBitmap_GetFormat(bitmap));
}
