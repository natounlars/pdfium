// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/fx_codec.h"

#include "core/fxcrt/check_op.h"
#include "core/fxcrt/numerics/safe_conversions.h"
#include "core/fxcrt/span_util.h"
#include "core/fxge/dib/fx_dib.h"

#if defined(PDF_USE_LIBYUV)
#include "third_party/libyuv/include/libyuv/convert_from_argb.h"
#include "third_party/libyuv/include/libyuv/planar_functions.h"
#else
#include <utility>

#include "core/fxcrt/zip.h"
#endif

#if BUILDFLAG(IS_WIN)
#include "core/fxcodec/basic/basicmodule.h"
#include "core/fxcodec/fax/faxmodule.h"
#include "core/fxcodec/flate/flatemodule.h"
#include "core/fxcodec/jpeg/jpegmodule.h"
#include "core/fxge/cfx_gemodule.h"
#endif

#if BUILDFLAG(IS_WIN)
namespace {

constexpr EncoderIface kEncoderIface = {
    BasicModule::A85Encode, FaxModule::FaxEncode, FlateModule::Encode,
    JpegModule::JpegEncode, BasicModule::RunLengthEncode};

}  // namespace
#endif

namespace fxcodec {

#ifdef PDF_ENABLE_XFA
CFX_DIBAttribute::CFX_DIBAttribute() = default;

CFX_DIBAttribute::~CFX_DIBAttribute() = default;
#endif  // PDF_ENABLE_XFA

namespace {

template <typename DestStruct, typename SrcStruct>
void SwapRGBImpl(pdfium::span<DestStruct> dest,
                 pdfium::span<const SrcStruct> src) {
  CHECK_LE(src.size(), dest.size());
  const int pixels = pdfium::checked_cast<int>(src.size());
#if defined(PDF_USE_LIBYUV)
  libyuv::RGB24ToRAW(pdfium::as_bytes(src).data(), 0,
                     pdfium::as_writable_bytes(dest).data(), 0, pixels, 1);
#else
  if (reinterpret_cast<const void*>(dest.data()) ==
      reinterpret_cast<const void*>(src.data())) {
    for (auto& pix : dest.first(src.size())) {
      std::swap(pix.red, pix.blue);
    }
    return;
  }
  for (auto [src_pix, dst_pix] : fxcrt::Zip(src, dest)) {
    // Compiler can't prove `src` and `dest` aren't aliased, so use locals to
    // avoid interleaved loads/stores.
    const uint8_t blue = src_pix.blue;
    const uint8_t green = src_pix.green;
    const uint8_t red = src_pix.red;
    dst_pix.blue = blue;
    dst_pix.green = green;
    dst_pix.red = red;
  }
#endif
}

template <typename DestStruct, typename SrcStruct>
void Swap4To3Impl(pdfium::span<DestStruct> dest,
                  pdfium::span<const SrcStruct> src) {
  CHECK_LE(src.size(), dest.size());
  const int pixels = pdfium::checked_cast<int>(src.size());
#if defined(PDF_USE_LIBYUV)
  libyuv::ARGBToRAW(pdfium::as_bytes(src).data(), 0,
                    pdfium::as_writable_bytes(dest).data(), 0, pixels, 1);
#else
  for (auto [src_pix, dst_pix] : fxcrt::Zip(src, dest)) {
    // Compiler can't prove `src` and `dest` aren't aliased, so use locals to
    // avoid interleaved loads/stores.
    const uint8_t blue = src_pix.blue;
    const uint8_t green = src_pix.green;
    const uint8_t red = src_pix.red;
    dst_pix.blue = blue;
    dst_pix.green = green;
    dst_pix.red = red;
  }
#endif
}

}  // namespace

void RGBToBGR(pdfium::span<FX_BGR_STRUCT<uint8_t>> dest,
              pdfium::span<const FX_RGB_STRUCT<uint8_t>> src) {
  SwapRGBImpl(dest, src);
}

void RGBToBGR(pdfium::span<FX_RGB_STRUCT<uint8_t>> dest,
              pdfium::span<const FX_BGR_STRUCT<uint8_t>> src) {
  SwapRGBImpl(dest, src);
}

void RGBAToBGR(pdfium::span<FX_BGR_STRUCT<uint8_t>> dest,
               pdfium::span<const FX_RGBA_STRUCT<uint8_t>> src) {
  Swap4To3Impl(dest, src);
}

void RGBAToBGR(pdfium::span<FX_RGB_STRUCT<uint8_t>> dest,
               pdfium::span<const FX_BGRA_STRUCT<uint8_t>> src) {
  Swap4To3Impl(dest, src);
}

void RegisterEncoders() {
#if BUILDFLAG(IS_WIN)
  CFX_GEModule::Get()->SetEncoderIface(&kEncoderIface);
#endif
}

}  // namespace fxcodec
