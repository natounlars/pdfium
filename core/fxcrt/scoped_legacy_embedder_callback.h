// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCRT_SCOPED_LEGACY_EMBEDDER_CALLBACK_H_
#define CORE_FXCRT_SCOPED_LEGACY_EMBEDDER_CALLBACK_H_

#include <mutex>

// Serializes legacy embedder callbacks that do not carry document-local
// ownership. In independent-document builds, V8 callers acquire their isolate
// and runtime locks before this gate. FontMapper may acquire its data mutex
// after the gate. The gate is recursive because existing callbacks may reenter
// PDFium on the same thread.
class ScopedLegacyEmbedderCallback final {
 public:
  ScopedLegacyEmbedderCallback();
  ~ScopedLegacyEmbedderCallback();

  // Returns whether the current thread owns the legacy callback gate.
  static bool IsEnteredForCurrentThread();

  ScopedLegacyEmbedderCallback(const ScopedLegacyEmbedderCallback&) = delete;
  ScopedLegacyEmbedderCallback& operator=(const ScopedLegacyEmbedderCallback&) =
      delete;

 private:
  std::unique_lock<std::recursive_mutex> lock_;
};

#endif  // CORE_FXCRT_SCOPED_LEGACY_EMBEDDER_CALLBACK_H_
