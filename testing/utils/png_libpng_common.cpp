// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/utils/png_libpng_common.h"

#include <stdint.h>

#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_memcpy_wrappers.h"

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
