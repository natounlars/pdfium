// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TESTING_HELPERS_READ_H_
#define TESTING_HELPERS_READ_H_

#include <stdint.h>

#include <string>
#include <vector>

// Reads and decodes a PNG file from `path` into a pixel buffer.
// When `reverse_byte_order` is true, pixels are returned in BGRA format;
// otherwise, RGBA format.
// Returns an empty vector on failure.
std::vector<uint8_t> ReadPng(const std::string& path,
                             bool reverse_byte_order,
                             int* width,
                             int* height);

#endif  // TESTING_HELPERS_READ_H_
