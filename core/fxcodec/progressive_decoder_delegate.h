// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_PROGRESSIVE_DECODER_DELEGATE_H_
#define CORE_FXCODEC_PROGRESSIVE_DECODER_DELEGATE_H_

#include <stdint.h>

#include <optional>

#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcrt/span.h"
#include "core/fxge/dib/fx_dib.h"
namespace fxcodec {

class ProgressiveDecoderDelegate {
 public:
  // Do not use `FXDIB_Format` here since these decoders can return pixel
  // formats not supported by it.
  enum class Format : uint16_t {
    kInvalid = 0,
    k8bppGray = 0x108,
    k8bppRgb = 0x008,
    kRgb = 0x018,
    kRgb32 = 0x020,
    kArgb = 0x220,
    kCmyk = 0x120,
  };

  virtual ~ProgressiveDecoderDelegate() = default;
  // 1. I/O: Refills input buffer from the file stream when decoder runs out of
  // data. If rcd_pos has a value, sets offset_ to rcd_pos before refilling.
  virtual bool ReadMoreData(FXCODEC_STATUS* err_status,
                            std::optional<uint32_t> rcd_pos = std::nullopt) = 0;

  // Returns the current reading offset in the underlying input stream.
  virtual uint32_t GetCurrentInputPosition() const = 0;

  // Decoders use either (2 and 3) for scanline resampling (e.g. BMP, GIF,
  // JPEG), or (4 and 5) for direct buffer writing (e.g. PNG).

  // 2. Scaling: Prepares resampler weights and scanline buffer. Optionally sets
  // the color palette and fills the destination bitmap with a background color.
  // Returns true to proceed with decoding, or false to abort (e.g. during image
  // type detection).
  virtual bool PrepareScanlineResampling(
      int src_width,
      int src_height,
      Format src_format,
      pdfium::span<const FX_ARGB> palette = {},
      std::optional<FX_ARGB> fill_argb = std::nullopt) = 0;

  // 3. Scaling: Resamples a single decoded scanline into device_bitmap_.
  virtual void ResampleScanline(int line,
                                pdfium::span<const uint8_t> src_span,
                                Format src_format) = 0;

  // 4. Direct Output: Returns a writable span for a scanline in device_bitmap_.
  virtual pdfium::span<uint8_t> AskScanlineBuf(int line) = 0;

  // 5. Direct Output: Returns a writable span for the entire device_bitmap_.
  virtual pdfium::span<uint8_t> AskImageBuf() = 0;
};

}  // namespace fxcodec

using fxcodec::ProgressiveDecoderDelegate;

#endif  // CORE_FXCODEC_PROGRESSIVE_DECODER_DELEGATE_H_
