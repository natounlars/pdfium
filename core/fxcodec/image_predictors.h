// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_IMAGE_PREDICTORS_H_
#define CORE_FXCODEC_IMAGE_PREDICTORS_H_

#include <stddef.h>
#include <stdint.h>

#include "core/fxcodec/data_and_bytes_consumed.h"
#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/span.h"

namespace fxcodec {

enum class PredictorType : uint8_t { kNone, kTiff, kPng };

// Values come from ISO 32000-1:2008, table 10.
PredictorType GetPredictor(int predictor);

const DataAndBytesConsumed ApplyPredictor(DataVector<uint8_t> decoded_buf,
                                          int predictor,
                                          int colors,
                                          int bits_per_component,
                                          int columns,
                                          uint32_t bytes_consumed);

void PngPredictLine(pdfium::span<uint8_t> dest_span,
                    pdfium::span<const uint8_t> src_span,
                    pdfium::span<const uint8_t> last_span,
                    size_t row_size,
                    uint32_t bytes_per_pixel);

void TiffPredictLine(pdfium::span<uint8_t> dest_span,
                     int bits_per_component,
                     int colors,
                     int columns);

<<<<<<< PATCH SET (b346dcb59c30ad4cb0b24f653b92106fcb59a99f Consolidate predictor switching into image_predictors)
||||||| BASE      (0dd4d4b283fad8e24b45083ce07a74f57665eac0 Add tests for Brotli /DecodeParms)
bool TiffPredictor(int colors,
                   int bits_per_component,
                   int columns,
                   pdfium::span<uint8_t> data_span);

=======
bool TiffPredictor(int colors,
                   int bits_per_component,
                   int columns,
                   pdfium::span<uint8_t> data_span);

}  // namespace fxcodec

>>>>>>> BASE      (0d8328ef6da1535804633d0d95cbc29db39f002f Add tests for Brotli /DecodeParms)
#endif  // CORE_FXCODEC_IMAGE_PREDICTORS_H_
