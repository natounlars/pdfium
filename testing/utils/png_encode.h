// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TESTING_UTILS_PNG_ENCODE_H_
#define TESTING_UTILS_PNG_ENCODE_H_

#include <stdint.h>

#include <vector>

#include "core/fxcrt/span.h"
#include "public/fpdfview.h"

std::vector<uint8_t> EncodePng(pdfium::span<const uint8_t> input,
                               int width,
                               int height,
                               int stride,
                               int format);

std::vector<uint8_t> EncodePng(FPDF_BITMAP bitmap);

// Encode a BGR pixel array into a PNG.
std::vector<uint8_t> EncodeBGRPng(pdfium::span<const uint8_t> input,
                                  int width,
                                  int height,
                                  int row_byte_width);

// Encode an RGBA pixel array into a PNG.
std::vector<uint8_t> EncodeRGBAPng(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width);

// Encode a BGRA pixel array into a PNG.
std::vector<uint8_t> EncodeBGRAPng(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width,
                                   bool discard_transparency);

// Encode a grayscale pixel array into a PNG.
std::vector<uint8_t> EncodeGrayPng(pdfium::span<const uint8_t> input,
                                   int width,
                                   int height,
                                   int row_byte_width);

#ifdef PDF_ENABLE_SKIA
std::vector<uint8_t> EncodeBGRAPremulPng(pdfium::span<const uint8_t> input,
                                         int width,
                                         int height,
                                         int row_byte_width);
#endif  // PDF_ENABLE_SKIA

#endif  // TESTING_UTILS_PNG_ENCODE_H_
