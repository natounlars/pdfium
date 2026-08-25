// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TESTING_UTILS_PNG_DECODE_H_
#define TESTING_UTILS_PNG_DECODE_H_

#include <stdint.h>

#include <vector>

#include "core/fxcrt/span.h"

// Decode a PNG into an RGBA pixel array, or BGRA pixel array if
// |reverse_byte_order| is set to true.
std::vector<uint8_t> DecodePng(pdfium::span<const uint8_t> input,
                               bool reverse_byte_order,
                               int* width,
                               int* height);

#endif  // TESTING_UTILS_PNG_DECODE_H_
