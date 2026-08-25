// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/utils/png_decode.h"

#include <stdint.h>

#include <memory>
#include <vector>

#include "core/fxcrt/span.h"
#include "third_party/skia/include/codec/SkCodec.h"
#include "third_party/skia/include/codec/SkPngDecoder.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "third_party/skia/include/core/SkData.h"
#include "third_party/skia/include/core/SkImageInfo.h"

std::vector<uint8_t> DecodePng(pdfium::span<const uint8_t> input,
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
