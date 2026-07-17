// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcrt/scoped_legacy_embedder_callback.h"

#include "core/fxcrt/check_op.h"

namespace {

thread_local int g_legacy_embedder_callback_depth = 0;

std::recursive_mutex& LegacyEmbedderCallbackMutex() {
  static auto* const mutex = new std::recursive_mutex;
  return *mutex;
}

}  // namespace

ScopedLegacyEmbedderCallback::ScopedLegacyEmbedderCallback()
    : lock_(LegacyEmbedderCallbackMutex()) {
  ++g_legacy_embedder_callback_depth;
}

ScopedLegacyEmbedderCallback::~ScopedLegacyEmbedderCallback() {
  CHECK_GT(g_legacy_embedder_callback_depth, 0);
  --g_legacy_embedder_callback_depth;
}

// static
bool ScopedLegacyEmbedderCallback::IsEnteredForCurrentThread() {
  return g_legacy_embedder_callback_depth > 0;
}
