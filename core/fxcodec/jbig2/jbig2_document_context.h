// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_JBIG2_JBIG2_DOCUMENT_CONTEXT_H_
#define CORE_FXCODEC_JBIG2_JBIG2_DOCUMENT_CONTEXT_H_

#include <stdint.h>

#include <list>
#include <memory>
#include <utility>

#include "core/fxcrt/retain_ptr.h"

class CJBig2_Context;

#if defined(PDF_ENABLE_RUST_JBIG2)
namespace fxcodec::jbig2_rs {
struct JBig2_DocumentContext;
}  // namespace fxcodec::jbig2_rs
#endif

// Holds per-document JBig2 related data.
class JBig2_DocumentContext {
 public:
  JBig2_DocumentContext();
  ~JBig2_DocumentContext();

  // Parsed global segment streams (the /JBIG2Globals of a PDF image), keyed
  // by the stream's cache key. All JBIG2 images in a document commonly share
  // one globals stream, so keeping the parsed result, including its symbol
  // dictionaries, lets later images skip decoding and parsing it, and skip
  // loading its data altogether.
  //
  // The Rust decoder keeps its own parsed global segment streams, see
  // GetRustContext(). This checks the ones of the decoder that
  // Jbig2Decoder::StartDecode() currently uses.
  bool HasGlobalContext(uint64_t key) const;
  RetainPtr<CJBig2_Context> GetGlobalContext(uint64_t key);
  void AddGlobalContext(uint64_t key, RetainPtr<CJBig2_Context> context);

#if defined(PDF_ENABLE_RUST_JBIG2)
  // What the Rust decoder in core/fxcodec/jbig2_rs has instead of this class.
  fxcodec::jbig2_rs::JBig2_DocumentContext& GetRustContext();
#endif

 private:
#if defined(PDF_ENABLE_RUST_JBIG2)
  struct RustContext;
  std::unique_ptr<RustContext> rust_context_;
#endif

  // Most recently used first.
  std::list<std::pair<uint64_t, RetainPtr<CJBig2_Context>>> global_contexts_;
};

#endif  // CORE_FXCODEC_JBIG2_JBIG2_DOCUMENT_CONTEXT_H_
