// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_PREDICTORS_IMAGE_PREDICTORS_H_
#define CORE_FXCODEC_PREDICTORS_IMAGE_PREDICTORS_H_

#include <stddef.h>
#include <stdint.h>

<<<<<<< PATCH SET (b864e2610e3823c3aa7836087a97dd7c2280a477 Extract and validate decode parameters using a helper functi)
#include "core/fpdfapi/parser/cpdf_dictionary.h"
||||||| BASE      (b04a025f7a5a9946cac226b205f0b12df439084c Use kTiff predictor enum value instead of kFlate)
=======
#include <optional>

>>>>>>> BASE      (fb1c4a5edb2d108cf7774c8874910622c6321e4e Move Flate predictor functions to standalone files)
#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/span.h"

enum class PredictorType : uint8_t { kNone, kFlate, kPng };
PredictorType GetPredictor(int predictor);
struct DecodeParams {
  int predictor = 0;
  int colors = 0;
  int bits_per_component = 0;
  int columns = 0;
  bool early_change = true;
};

std::optional<DecodeParams> GetAndCheckDecodeParams(
    const CPDF_Dictionary* params);

void PngPredictLine(pdfium::span<uint8_t> dest_span,
                    pdfium::span<const uint8_t> src_span,
                    pdfium::span<const uint8_t> last_span,
                    size_t row_size,
                    uint32_t bytes_per_pixel);

std::optional<DataVector<uint8_t>> PngPredict(
    int Colors,
    int BitsPerComponent,
    int Columns,
    pdfium::span<const uint8_t> src_span);

void TiffPredictLine(pdfium::span<uint8_t> dest_span,
                     int BitsPerComponent,
                     int Colors,
                     int Columns);

bool TiffPredict(int Colors,
                 int BitsPerComponent,
                 int Columns,
                 pdfium::span<uint8_t> data_span);

#endif  // CORE_FXCODEC_PREDICTORS_IMAGE_PREDICTORS_H_
