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

class CJBig2_GlobalSegments;
class CJBig2_SymbolDict;

// Cache is keyed by both the key of a stream and an index within the stream.
using CJBig2_CompoundKey = std::pair<uint64_t, uint32_t>;
using CJBig2_CachePair =
    std::pair<CJBig2_CompoundKey, std::unique_ptr<CJBig2_SymbolDict>>;

// Holds per-document JBig2 related data.
class JBig2_DocumentContext {
 public:
  JBig2_DocumentContext();
  ~JBig2_DocumentContext();

  std::list<CJBig2_CachePair>* GetSymbolDictCache() {
    return &symbol_dict_cache_;
  }

  // Parsed global segment streams (the /JBIG2Globals of a PDF image). All
  // JBIG2 images in a document commonly share one globals stream, so keeping
  // the parsed result lets later images skip decoding and parsing it, and skip
  // loading its data altogether.
  //
  // `key` is the globals stream's CPDF_Object::KeyForCache(), or 0 if there is
  // no globals stream. Nothing is stored or found for 0.

  // Does not affect the most-recently-used order. For checking whether the
  // globals stream has to be loaded at all.
  bool HasGlobalSegments(uint64_t key) const;

  // Returns the entry for `key` and makes it the most recently used one, or
  // returns nullptr if there is none.
  RetainPtr<CJBig2_GlobalSegments> GetGlobalSegments(uint64_t key);

  // Adds an entry as the most recently used one. Only a few entries are kept;
  // this drops the least recently used ones beyond that.
  void AddGlobalSegments(uint64_t key,
                         RetainPtr<CJBig2_GlobalSegments> segments);

 private:
  std::list<CJBig2_CachePair> symbol_dict_cache_;
  // Most recently used first.
  std::list<std::pair<uint64_t, RetainPtr<CJBig2_GlobalSegments>>>
      global_segments_;
};

#endif  // CORE_FXCODEC_JBIG2_JBIG2_DOCUMENT_CONTEXT_H_
