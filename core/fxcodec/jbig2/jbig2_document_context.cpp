// Copyright 2019 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/jbig2/jbig2_document_context.h"

#include "core/fxcodec/jbig2/jbig2_context.h"

#if defined(PDF_ENABLE_RUST_JBIG2)
#include "core/fxcodec/jbig2/jbig2_decoder.h"
#include "core/fxcodec/jbig2_rs/jbig2_decoder.rs.h"

struct JBig2_DocumentContext::RustContext {
  rust::Box<fxcodec::jbig2_rs::JBig2_DocumentContext> context =
      fxcodec::jbig2_rs::CreateDocumentContext();
};
#endif

JBig2_DocumentContext::JBig2_DocumentContext() = default;

JBig2_DocumentContext::~JBig2_DocumentContext() = default;

bool JBig2_DocumentContext::HasGlobalContext(uint64_t key) const {
#if defined(PDF_ENABLE_RUST_JBIG2)
  if (fxcodec::Jbig2Decoder::UseRustDecoder()) {
    return rust_context_ && rust_context_->context->HasGlobalContext(key);
  }
#endif

  for (const auto& entry : global_contexts_) {
    if (entry.first == key) {
      return true;
    }
  }
  return false;
}

RetainPtr<CJBig2_Context> JBig2_DocumentContext::GetGlobalContext(
    uint64_t key) {
  for (auto it = global_contexts_.begin(); it != global_contexts_.end(); ++it) {
    if (it->first == key) {
      RetainPtr<CJBig2_Context> context = it->second;
      global_contexts_.splice(global_contexts_.begin(), global_contexts_, it);
      return context;
    }
  }
  return nullptr;
}

void JBig2_DocumentContext::AddGlobalContext(
    uint64_t key,
    RetainPtr<CJBig2_Context> context) {
  // A parsed global stream retains its symbol dictionaries, which can be
  // large, so keep only a few.
  static constexpr size_t kMaxGlobalContexts = 2;
  while (global_contexts_.size() >= kMaxGlobalContexts) {
    global_contexts_.pop_back();
  }
  global_contexts_.emplace_front(key, std::move(context));
}

#if defined(PDF_ENABLE_RUST_JBIG2)
fxcodec::jbig2_rs::JBig2_DocumentContext&
JBig2_DocumentContext::GetRustContext() {
  if (!rust_context_) {
    rust_context_ = std::make_unique<RustContext>();
  }
  return *rust_context_->context;
}
#endif
