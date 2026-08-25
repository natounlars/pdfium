// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/helpers/read.h"

#include <stdint.h>

#include <string>
#include <vector>

#include "testing/utils/file_util.h"
#include "testing/utils/png_decode.h"

std::vector<uint8_t> ReadPng(const std::string& path,
                             bool reverse_byte_order,
                             int* width,
                             int* height) {
  std::vector<uint8_t> file_contents = GetFileContents(path.c_str());
  if (file_contents.empty()) {
    return {};
  }
  return DecodePng(file_contents, reverse_byte_order, width, height);
}
