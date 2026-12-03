// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_JBIG2_JBIG2_DECODER_H_
#define CORE_FXCODEC_JBIG2_JBIG2_DECODER_H_

#include <stdint.h>

#include <memory>

#include "core/fxcodec/fx_codec_def.h"
#include "core/fxcrt/raw_span.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"

class CJBig2_Context;
class JBig2_DocumentContext;
class PauseIndicatorIface;

namespace fxcodec {

class Jbig2Context {
 public:
  Jbig2Context();
  ~Jbig2Context();

  uint32_t width_ = 0;
  uint32_t height_ = 0;
  uint64_t global_key_ = 0;
  uint64_t src_key_ = 0;
  pdfium::raw_span<const uint8_t> global_span_;
  pdfium::raw_span<const uint8_t> src_span_;
  pdfium::raw_span<uint8_t> dest_buf_;
  uint32_t dest_pitch_ = 0;
  RetainPtr<CJBig2_Context> context_;

#if defined(PDF_ENABLE_RUST_JBIG2)
  // The Rust decoder's context. Set while the Rust decoder decodes, in which
  // case `context_` is not set.
  struct RustContext;
  std::unique_ptr<RustContext> rust_context_;
#endif
};

class Jbig2Decoder {
 public:
  static FXCODEC_STATUS StartDecode(
      Jbig2Context* pJbig2Context,
      JBig2_DocumentContext* pJbig2DocumentContext,
      uint32_t width,
      uint32_t height,
      pdfium::span<const uint8_t> src_span,
      uint64_t src_key,
      // `global_span` may be empty when `pJbig2DocumentContext` already has
      // the parsed globals for `global_key`, see
      // JBig2_DocumentContext::HasGlobalContext().
      pdfium::span<const uint8_t> global_span,
      uint64_t global_key,
      pdfium::span<uint8_t> dest_buf,
      uint32_t dest_pitch,
      PauseIndicatorIface* pPause,
      bool reject_large_regions_when_fuzzing);

  static FXCODEC_STATUS ContinueDecode(Jbig2Context* pJbig2Context,
                                       PauseIndicatorIface* pPause);

  // There are two JBIG2 decoders: The C++ one in this directory, and a Rust
  // port of it in core/fxcodec/jbig2_rs. This selects the one that later
  // StartDecode() calls use. Builds without PDF_ENABLE_RUST_JBIG2 only have
  // the C++ decoder; this returns false if `use_rust_decoder` is true in them.
  static bool SetUseRustDecoder(bool use_rust_decoder);
  // Whether StartDecode() uses the Rust decoder. Always false in builds
  // without PDF_ENABLE_RUST_JBIG2.
  static bool UseRustDecoder();

  Jbig2Decoder() = delete;
  Jbig2Decoder(const Jbig2Decoder&) = delete;
  Jbig2Decoder& operator=(const Jbig2Decoder&) = delete;
};

}  // namespace fxcodec

using Jbig2Context = fxcodec::Jbig2Context;
using Jbig2Decoder = fxcodec::Jbig2Decoder;

#endif  // CORE_FXCODEC_JBIG2_JBIG2_DECODER_H_
