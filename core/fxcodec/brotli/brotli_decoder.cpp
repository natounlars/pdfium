// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/brotli/brotli_decoder.h"

#include <memory>
#include <optional>
#include <utility>

#include "core/fxcodec/image_predictors.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/fx_extension.h"
#include "core/fxcrt/numerics/safe_conversions.h"
#include "third_party/brotli/include/brotli/decode.h"

namespace {

constexpr size_t kMaxDecodeBytes = 1024 * 1024 * 1024;
bool g_brotli_enabled = false;

struct BrotliDecoderStateDeleter {
  void operator()(struct BrotliDecoderStateStruct* ptr) const {
    BrotliDecoderDestroyInstance(ptr);
  }
};

}  // namespace

DataAndBytesConsumed BrotliDecoder::Decode(pdfium::span<const uint8_t> src_span,
                                           int predictor_value,
                                           int colors,
                                           int bits_per_component,
                                           int columns,
                                           uint32_t estimated_decode_size) {
  CHECK(g_brotli_enabled);
  if (src_span.empty()) {
    return {DataVector<uint8_t>(), FX_INVALID_OFFSET};
  }
  if (estimated_decode_size == 0) {
    estimated_decode_size = pdfium::checked_cast<uint32_t>(src_span.size());
  }
  if (estimated_decode_size > kMaxDecodeBytes) {
    return {DataVector<uint8_t>(), FX_INVALID_OFFSET};
  }
  std::unique_ptr<BrotliDecoderState, BrotliDecoderStateDeleter> state(
      BrotliDecoderCreateInstance(nullptr, nullptr, nullptr));
  if (!state) {
    return {DataVector<uint8_t>(), FX_INVALID_OFFSET};
  }

  DataVector<uint8_t> decoded_buffer(estimated_decode_size);
  size_t available_in = src_span.size();
  const uint8_t* next_in = src_span.data();
  size_t total_out = 0;

  while (true) {
    auto output_span = pdfium::span(decoded_buffer).subspan(total_out);
    size_t available_out = output_span.size();
    uint8_t* next_out = output_span.data();
    BrotliDecoderResult result =
        BrotliDecoderDecompressStream(state.get(), &available_in, &next_in,
                                      &available_out, &next_out, &total_out);
    if (result == BROTLI_DECODER_RESULT_NEEDS_MORE_OUTPUT &&
        decoded_buffer.size() <= kMaxDecodeBytes / 2) {
      decoded_buffer.resize(decoded_buffer.size() * 2);
      continue;
    }
    if (result == BROTLI_DECODER_RESULT_SUCCESS) {
      decoded_buffer.resize(total_out);
      PredictorType predictor = GetPredictor(predictor_value);
<<<<<<< PATCH SET (a12f2cba776fe44b71ed3d0b020a918a5122339e Update BrotliDecoder::Decode() to return FX_INVALID_OFFSET o)
      switch (predictor) {
        case PredictorType::kNone: {
          return {std::move(decoded_buffer),
                  static_cast<uint32_t>(src_span.subspan(available_in).size())};
        }
        case PredictorType::kPng: {
          std::optional<DataVector<uint8_t>> data = PngPredictor(
              colors, bits_per_component, columns, std::move(decoded_buffer));
          if (data.has_value()) {
            return {
                std::move(data.value()),
                static_cast<uint32_t>(src_span.subspan(available_in).size())};
          }
          return {DataVector<uint8_t>(), FX_INVALID_OFFSET};
        }
        case PredictorType::kTiff: {
          bool success = TiffPredictor(colors, bits_per_component, columns,
                                       pdfium::span(decoded_buffer));
          return {std::move(decoded_buffer),
                  (success ? static_cast<uint32_t>(
                                 src_span.subspan(available_in).size())
                           : 0)};
        }
      }
||||||| BASE      (bfc16826bae5066f50f34bca0e6c6a1006020860 Support DecodeParams in BrotliDecoder)
      switch (predictor) {
        case PredictorType::kNone: {
          return {std::move(decoded_buffer),
                  static_cast<uint32_t>(src_span.subspan(available_in).size())};
        }
        case PredictorType::kPng: {
          std::optional<DataVector<uint8_t>> data = PngPredictor(
              colors, bits_per_component, columns, std::move(decoded_buffer));
          if (data.has_value()) {
            return {
                std::move(data.value()),
                static_cast<uint32_t>(src_span.subspan(available_in).size())};
          }
          return {DataVector<uint8_t>(), 0u};
        }
        case PredictorType::kTiff: {
          bool success = TiffPredictor(colors, bits_per_component, columns,
                                       pdfium::span(decoded_buffer));
          return {std::move(decoded_buffer),
                  (success ? static_cast<uint32_t>(
                                 src_span.subspan(available_in).size())
                           : 0)};
        }
      }
=======
      return SwitchPredictor(std::move(decoded_buffer), predictor_value, colors,
                             bits_per_component, columns);
>>>>>>> BASE      (ef693a622969f741888692f9264f88d494ca9528 Support DecodeParams in BrotliDecoder)
    }
    return {DataVector<uint8_t>(), FX_INVALID_OFFSET};
  }
}

void BrotliDecoder::SetBrotliEnabled(bool enabled) {
  g_brotli_enabled = enabled;
}

bool BrotliDecoder::GetBrotliEnabled() {
  return g_brotli_enabled;
}
