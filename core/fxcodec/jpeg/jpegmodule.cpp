// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/jpeg/jpegmodule.h"

#include <memory>
#include <optional>

#include "build/build_config.h"
#include "core/fxcodec/jpeg/libjpeg_scanline_decoder.h"
#include "core/fxcodec/scanlinedecoder.h"
#include "core/fxcrt/span.h"

#if defined(PDF_ENABLE_RUST_JPEG)
#include "core/fxcodec/jpeg/skia_scanline_decoder.h"
#endif

#if BUILDFLAG(IS_WIN)
#include "core/fxcodec/jpeg/jpeg_common.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_memory.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/numerics/safe_conversions.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxge/dib/cfx_dibbase.h"
#include "core/fxge/dib/fx_dib.h"
#endif  // BUILDFLAG(IS_WIN)

namespace fxcodec {

#if BUILDFLAG(IS_WIN)
namespace {

bool JpegEncodeWithDestAndLine(JpegCompressCommon* compress_common,
                              const RetainPtr<const CFX_DIBBase>& pSource,
                              uint8_t* line_buf,
                              uint32_t width,
                              uint32_t pitch,
                              int bytes_per_pixel,
                              uint32_t nComponents,
                              uint8_t** dest_buf,
                              uint32_t* dest_buf_length) {
  if (!jpeg_common_set_defaults(compress_common) ||
      !jpeg_common_start_compress(compress_common, TRUE)) {
    return false;
  }

  JSAMPROW row_pointer[1];
  JDIMENSION row;
  while (compress_common->cinfo.next_scanline <
         compress_common->cinfo.image_height) {
    pdfium::span<const uint8_t> src_scan =
        pSource->GetScanline(compress_common->cinfo.next_scanline);
    if (nComponents > 1) {
      uint8_t* dest_scan = line_buf;
      if (nComponents == 3) {
        UNSAFE_TODO({
          for (uint32_t i = 0; i < width; i++) {
            ReverseCopy3Bytes(dest_scan, src_scan.data());
            dest_scan += 3;
            src_scan = src_scan.subspan(static_cast<size_t>(bytes_per_pixel));
          }
        });
      } else {
        UNSAFE_TODO({
          for (uint32_t i = 0; i < pitch; i++) {
            *dest_scan++ = ~src_scan.front();
            src_scan = src_scan.subspan<1u>();
          }
        });
      }
      row_pointer[0] = line_buf;
    } else {
      row_pointer[0] = const_cast<uint8_t*>(src_scan.data());
    }
    row = compress_common->cinfo.next_scanline;
    if (jpeg_common_write_scanlines(compress_common, row_pointer, 1) < 0) {
      return false;
    }
    UNSAFE_TODO({
      if (compress_common->cinfo.next_scanline == row) {
        static constexpr size_t kJpegBlockSize = 1048576;
        *dest_buf =
            FX_Realloc(uint8_t, *dest_buf, *dest_buf_length + kJpegBlockSize);
        compress_common->dest_mgr.next_output_byte =
            *dest_buf + *dest_buf_length -
            compress_common->dest_mgr.free_in_buffer;
        *dest_buf_length += kJpegBlockSize;
        compress_common->dest_mgr.free_in_buffer += kJpegBlockSize;
      }
    });
  }
  return !!jpeg_common_finish_compress(compress_common);
}

bool JpegEncodeWithDest(const RetainPtr<const CFX_DIBBase>& pSource,
                        uint32_t width,
                        uint32_t height,
                        uint32_t pitch,
                        uint32_t nComponents,
                        int bytes_per_pixel,
                        uint8_t** dest_buf,
                        uint32_t dest_buf_length,
                        size_t* dest_size) {
  JpegCompressCommon compress_common = {};
  if (!jpeg_common_create_compress(&compress_common)) {
    return false;
  }

  compress_common.dest_mgr.next_output_byte = *dest_buf;
  compress_common.dest_mgr.free_in_buffer = dest_buf_length;
  compress_common.cinfo.image_width = width;
  compress_common.cinfo.image_height = height;
  compress_common.cinfo.input_components = nComponents;
  if (nComponents == 1) {
    compress_common.cinfo.in_color_space = JCS_GRAYSCALE;
  } else if (nComponents == 3) {
    compress_common.cinfo.in_color_space = JCS_RGB;
  } else {
    compress_common.cinfo.in_color_space = JCS_CMYK;
  }

  uint8_t* line_buf = nullptr;
  if (nComponents > 1) {
    line_buf = FX_Alloc2D(uint8_t, width, nComponents);
  }

  bool success = JpegEncodeWithDestAndLine(
      &compress_common, pSource, line_buf, width, pitch, bytes_per_pixel,
      nComponents, dest_buf, &dest_buf_length);

  if (success) {
    *dest_size = dest_buf_length -
                 static_cast<size_t>(compress_common.dest_mgr.free_in_buffer);
  }

  jpeg_common_destroy_compress(&compress_common);
  FX_Free(line_buf);
  return success;
}

}  // namespace
#endif  // BUILDFLAG(IS_WIN)

// static
std::unique_ptr<ScanlineDecoder> JpegModule::CreateDecoder(
    pdfium::span<const uint8_t> src_span,
    uint32_t width,
    uint32_t height,
    int nComps,
    bool ColorTransform,
    uint32_t scale_denom) {
#if defined(PDF_ENABLE_RUST_JPEG)
  auto decoder = SkiaScanlineDecoder::Create(src_span, width, height, nComps,
                                             ColorTransform, scale_denom);
  if (decoder) {
    return decoder;
  }
#endif
  return LibjpegScanlineDecoder::Create(src_span, width, height, nComps,
                                        ColorTransform, scale_denom);
}

// static
std::optional<JpegModule::ImageInfo> JpegModule::LoadInfo(
    pdfium::span<const uint8_t> src_span) {
#if defined(PDF_ENABLE_RUST_JPEG)
  auto info = SkiaScanlineDecoder::LoadInfo(src_span);
  if (info.has_value()) {
    return info;
  }
#endif
  return LibjpegScanlineDecoder::LoadInfo(src_span);
}

#if BUILDFLAG(IS_WIN)
bool JpegModule::JpegEncode(const RetainPtr<const CFX_DIBBase>& pSource,
                            uint8_t** dest_buf,
                            size_t* dest_size) {
  const int bytes_per_pixel = pSource->GetBPP() / 8;
  uint32_t nComponents = bytes_per_pixel >= 3 ? 3 : 1;
  uint32_t pitch = pSource->GetPitch();
  uint32_t width = pdfium::checked_cast<uint32_t>(pSource->GetWidth());
  uint32_t height = pdfium::checked_cast<uint32_t>(pSource->GetHeight());
  FX_SAFE_UINT32 safe_buf_len = width;
  safe_buf_len *= height;
  safe_buf_len *= nComponents;
  safe_buf_len += 1024;
  if (!safe_buf_len.IsValid()) {
    return false;
  }

  uint32_t dest_buf_length = safe_buf_len.ValueOrDie();
  *dest_buf = FX_TryAlloc(uint8_t, dest_buf_length);
  const int MIN_TRY_BUF_LEN = 1024;
  while (!(*dest_buf) && dest_buf_length > MIN_TRY_BUF_LEN) {
    dest_buf_length >>= 1;
    *dest_buf = FX_TryAlloc(uint8_t, dest_buf_length);
  }
  if (!(*dest_buf)) {
    return false;
  }

  if (!JpegEncodeWithDest(pSource, width, height, pitch, nComponents,
                          bytes_per_pixel, dest_buf, dest_buf_length,
                          dest_size)) {
    FX_Free(*dest_buf);
    *dest_buf = nullptr;
    return false;
  }

  return true;
}
#endif  // BUILDFLAG(IS_WIN)

}  // namespace fxcodec
