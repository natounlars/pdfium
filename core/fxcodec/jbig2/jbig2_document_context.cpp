// Copyright 2019 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/jbig2/jbig2_document_context.h"

#include "core/fxcodec/jbig2/jbig2_context.h"
#include "core/fxcodec/jbig2/jbig2_image.h"
#include "core/fxcodec/jbig2/jbig2_symbol_dict.h"

JBig2_DocumentContext::JBig2_DocumentContext() = default;

JBig2_DocumentContext::~JBig2_DocumentContext() = default;

bool JBig2_DocumentContext::HasGlobalSegments(uint64_t key) const {
  for (const auto& entry : global_segments_) {
    if (entry.first == key) {
      return true;
    }
  }
  return false;
}

RetainPtr<CJBig2_GlobalSegments> JBig2_DocumentContext::GetGlobalSegments(
    uint64_t key) {
  for (auto it = global_segments_.begin(); it != global_segments_.end(); ++it) {
    if (it->first == key) {
      // splice() does not invalidate `it`.
      global_segments_.splice(global_segments_.begin(), global_segments_, it);
      return it->second;
    }
  }
  return nullptr;
}

void JBig2_DocumentContext::AddGlobalSegments(
    uint64_t key,
    RetainPtr<CJBig2_GlobalSegments> segments) {
  if (key == 0) {
    return;
  }
  // A parsed global stream retains its symbol dictionaries, which can be
  // large, so keep only a few, like the symbol dictionary cache does.
  static constexpr size_t kMaxGlobalSegments = 2;
  while (global_segments_.size() >= kMaxGlobalSegments) {
    global_segments_.pop_back();
  }
  global_segments_.emplace_front(key, std::move(segments));
}
