// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_PREDICTORS_IMAGE_PREDICTORS_H_
#define CORE_FXCODEC_PREDICTORS_IMAGE_PREDICTORS_H_

<<<<<<< PATCH SET (fb1c4a5edb2d108cf7774c8874910622c6321e4e Move Flate predictor functions to standalone files)
#include <stddef.h>
#include <stdint.h>

#include <optional>

#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/span.h"

enum class PredictorType : uint8_t { kNone, kFlate, kPng };
PredictorType GetPredictor(int predictor);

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
||||||| BASE      (e2fba6a9286aea6fdb1bb2bc70eed03870410968 Change CPDF_StreamParser::GetNextWord() to return a bool)
=======
#include <optional>
#include <stddef.h>
#include <stdint.h>

#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/span.h"

enum class PredictorType : uint8_t { kNone, kTiff, kPng };
PredictorType GetPredictor(int predictor);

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
>>>>>>> BASE      (b04a025f7a5a9946cac226b205f0b12df439084c Use kTiff predictor enum value instead of kFlate)

#endif  // CORE_FXCODEC_PREDICTORS_IMAGE_PREDICTORS_H_
