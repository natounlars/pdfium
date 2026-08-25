// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TESTING_UTILS_PNG_LIBPNG_COMMON_H_
#define TESTING_UTILS_PNG_LIBPNG_COMMON_H_

#include <stdint.h>

enum class ColorFormat {
  // 3 bytes per pixel (packed), in RGB order regardless of endianness.
  // This is the native JPEG format.
  kRgb,

  // 3 bytes per pixel, in BGR order regardless of endianness.
  kBgr,

  // 4 bytes per pixel, in RGBA order in memory regardless of endianness.
  kRgba,

  // 4 bytes per pixel, in BGRA order in memory regardless of endianness.
  // This is the default Windows DIB order.
  kBgra,

  // 1 byte per pixel.
  kGray,
};

using FormatConverter = void (*)(const uint8_t* in,
                                 int w,
                                 uint8_t* out,
                                 bool* is_opaque);

// Converts BGRA->RGBA and RGBA->BGRA.
void ConvertBetweenBGRAandRGBA(const uint8_t* input,
                               int pixel_width,
                               uint8_t* output,
                               bool* is_opaque);

void ConvertBGRtoRGB(const uint8_t* bgr,
                     int pixel_width,
                     uint8_t* rgb,
                     bool* is_opaque);

void ConvertRGBAtoRGB(const uint8_t* rgba,
                      int pixel_width,
                      uint8_t* rgb,
                      bool* is_opaque);

void ConvertBGRAtoRGB(const uint8_t* bgra,
                      int pixel_width,
                      uint8_t* rgb,
                      bool* is_opaque);

void ConvertRGBtoBGRA(const uint8_t* rgb,
                      int pixel_width,
                      uint8_t* bgra,
                      bool* is_opaque);

void ConvertRGBtoRGBA(const uint8_t* rgb,
                      int pixel_width,
                      uint8_t* rgba,
                      bool* is_opaque);

#endif  // TESTING_UTILS_PNG_LIBPNG_COMMON_H_
