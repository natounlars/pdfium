// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_PREDICTORS_IMAGE_PREDICTORS_H_
#define CORE_FXCODEC_PREDICTORS_IMAGE_PREDICTORS_H_

#include <cstddef>
#include <cstdint>
#include <optional>

#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/fixed_size_data_vector.h"
#include "core/fxcrt/span.h"

enum class PredictorType : uint8_t { kNone, kTiff, kPng };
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

class PngPredictor {
 public:
  static void PredictLine(pdfium::span<uint8_t> dest_span,
                          pdfium::span<const uint8_t> src_span,
                          pdfium::span<const uint8_t> last_span,
                          size_t row_size,
                          uint32_t bytes_per_pixel);

  static std::optional<DataVector<uint8_t>> Predict(
      int Colors,
      int BitsPerComponent,
      int Columns,
      pdfium::span<const uint8_t> src_span);
};

class TiffPredictor {
 public:
  static void PredictLine(pdfium::span<uint8_t> dest_span,
                          int BitsPerComponent,
                          int Colors,
                          int Columns);

  static bool Predict(int Colors,
                      int BitsPerComponent,
                      int Columns,
                      pdfium::span<uint8_t> data_span);
};

#endif  // CORE_FXCODEC_PREDICTORS_IMAGE_PREDICTORS_H_
