// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/utils/bitmap_saver.h"

#include <limits.h>

#include <fstream>
#include <vector>

#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_safe_types.h"
#include "testing/png_codec/png_codec.h"

// static
std::vector<uint8_t> BitmapSaver::EncodeBitmapToPng(FPDF_BITMAP bitmap) {
  if (!bitmap) {
    return {};
  }
  const int stride = FPDFBitmap_GetStride(bitmap);
  const int width = FPDFBitmap_GetWidth(bitmap);
  const int height = FPDFBitmap_GetHeight(bitmap);
  if (stride <= 0 || width <= 0 || height <= 0) {
    return {};
  }
  if (stride > INT_MAX / height) {
    return {};
  }
  FX_SAFE_FILESIZE size = stride;
  size *= height;
  auto input = UNSAFE_TODO(
      pdfium::span(static_cast<const uint8_t*>(FPDFBitmap_GetBuffer(bitmap)),
                   pdfium::ValueOrDieForType<size_t>(size)));

  png_codec::PngFormat format;
  switch (FPDFBitmap_GetFormat(bitmap)) {
    case FPDFBitmap_Gray:
      format = png_codec::PngFormat::kGray;
      break;
    case FPDFBitmap_BGR:
      format = png_codec::PngFormat::kBgr;
      break;
    case FPDFBitmap_BGRx:
      format = png_codec::PngFormat::kBgrx;
      break;
    case FPDFBitmap_BGRA:
      format = png_codec::PngFormat::kBgra;
      break;
#ifdef PDF_ENABLE_SKIA
    case FPDFBitmap_BGRA_Premul:
      format = png_codec::PngFormat::kBgraPremul;
      break;
#endif
    default:
      return {};
  }
  return png_codec::Encode(input, width, height, stride, format);
}

// static
void BitmapSaver::WriteBitmapToPng(FPDF_BITMAP bitmap,
                                   const std::string& filename) {
  std::vector<uint8_t> png = EncodeBitmapToPng(bitmap);
  DCHECK(!png.empty());
  DCHECK_LT(filename.size(), 256u);

  std::ofstream png_file;
  png_file.open(filename, std::ios_base::out | std::ios_base::binary);
  png_file.write(reinterpret_cast<char*>(&png.front()), png.size());
  DCHECK(png_file.good());
  png_file.close();
}

// static
void BitmapSaver::WriteBitmapToPng(CFX_DIBitmap* bitmap,
                                   const std::string& filename) {
  WriteBitmapToPng(reinterpret_cast<FPDF_BITMAP>(bitmap), filename);
}
