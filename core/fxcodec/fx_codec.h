// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_FX_CODEC_H_
#define CORE_FXCODEC_FX_CODEC_H_

#include <stdint.h>

#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"

namespace fxcodec {

#ifdef PDF_ENABLE_XFA
class CFX_DIBAttribute {
 public:
  // Not an enum class yet because we still blindly cast integer results
  // from third-party libraries to this type.
  enum ResUnit : uint16_t {
    kResUnitNone = 0,
    kResUnitInch,
    kResUnitCentimeter,
    kResUnitMeter
  };

  CFX_DIBAttribute();
  ~CFX_DIBAttribute();

  int32_t x_dpi_ = -1;
  int32_t y_dpi_ = -1;
  ResUnit dpi_unit_ = kResUnitNone;
};
#endif  // PDF_ENABLE_XFA

void RGBToBGR(pdfium::span<FX_BGR_STRUCT<uint8_t>> dest,
              pdfium::span<const FX_RGB_STRUCT<uint8_t>> src);
void RGBToBGR(pdfium::span<FX_RGB_STRUCT<uint8_t>> dest,
              pdfium::span<const FX_BGR_STRUCT<uint8_t>> src);

void RGBAToBGR(pdfium::span<FX_BGR_STRUCT<uint8_t>> dest,
               pdfium::span<const FX_RGBA_STRUCT<uint8_t>> src);
void RGBAToBGR(pdfium::span<FX_RGB_STRUCT<uint8_t>> dest,
               pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src);

// Can be called only after CFX_GEModule::Create().
void RegisterEncoders();

}  // namespace fxcodec

#ifdef PDF_ENABLE_XFA
using CFX_DIBAttribute = fxcodec::CFX_DIBAttribute;
#endif

#endif  // CORE_FXCODEC_FX_CODEC_H_
