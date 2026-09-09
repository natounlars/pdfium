// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdint.h>

namespace fxcrt {

constexpr uint8_t CeilLog2(uint32_t value) {
  uint8_t temp = 0;
  while (static_cast<uint64_t>(1u << temp) < value) {
    ++temp;
  }
  return temp;
}

}  // namespace fxcrt
