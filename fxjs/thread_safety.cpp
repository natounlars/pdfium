// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/thread_safety.h"

#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/scoped_legacy_embedder_callback.h"

#if defined(PDF_ENABLE_V8)
namespace {

thread_local int g_fxjs_runtime_lock_depth = 0;
thread_local int g_fxjs_isolate_locker_depth = 0;
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
thread_local v8::Isolate* g_fxjs_isolate = nullptr;
#endif

std::recursive_mutex& FXJSRuntimeMutex() {
  static auto* const mutex = new std::recursive_mutex;
  return *mutex;
}

std::recursive_mutex& CheckedFXJSRuntimeMutex() {
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  CHECK(!ScopedLegacyEmbedderCallback::IsEnteredForCurrentThread() ||
        g_fxjs_runtime_lock_depth > 0);
#endif
  return FXJSRuntimeMutex();
}

v8::Isolate* CheckedFXJSIsolate(v8::Isolate* isolate) {
  CHECK(ScopedFXJSIsolateLocker::CanEnter(isolate));
  return isolate;
}

}  // namespace
#endif  // defined(PDF_ENABLE_V8)

ScopedFXJSRuntimeLock::ScopedFXJSRuntimeLock()
#if defined(PDF_ENABLE_V8)
    : lock_(CheckedFXJSRuntimeMutex())
#endif
{
#if defined(PDF_ENABLE_V8)
  ++g_fxjs_runtime_lock_depth;
#endif
}

ScopedFXJSRuntimeLock::~ScopedFXJSRuntimeLock() {
#if defined(PDF_ENABLE_V8)
  CHECK_GT(g_fxjs_runtime_lock_depth, 0);
  --g_fxjs_runtime_lock_depth;
#endif
}

// static
bool ScopedFXJSRuntimeLock::IsEnteredForCurrentThread() {
#if defined(PDF_ENABLE_V8)
  return g_fxjs_runtime_lock_depth > 0;
#else
  return false;
#endif
}

#if defined(PDF_ENABLE_V8)
ScopedFXJSIsolateLocker::ScopedFXJSIsolateLocker(v8::Isolate* isolate)
    : locker_(CheckedFXJSIsolate(isolate)), runtime_lock_() {
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  if (g_fxjs_isolate_locker_depth == 0) {
    g_fxjs_isolate = isolate;
  } else {
    CHECK_EQ(g_fxjs_isolate, isolate);
  }
#endif
  ++g_fxjs_isolate_locker_depth;
}

ScopedFXJSIsolateLocker::~ScopedFXJSIsolateLocker() {
  CHECK_GT(g_fxjs_isolate_locker_depth, 0);
  --g_fxjs_isolate_locker_depth;
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  if (g_fxjs_isolate_locker_depth == 0) {
    g_fxjs_isolate = nullptr;
  }
#endif
}

// static
bool ScopedFXJSIsolateLocker::CanEnter(v8::Isolate* isolate) {
#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  return true;
#else
  if (g_fxjs_isolate_locker_depth > 0) {
    return g_fxjs_isolate == isolate && g_fxjs_runtime_lock_depth > 0 &&
           v8::Locker::IsLocked(isolate);
  }
  if (g_fxjs_runtime_lock_depth > 0) {
    return false;
  }
  if (!ScopedLegacyEmbedderCallback::IsEnteredForCurrentThread()) {
    return true;
  }

  return false;
#endif
}

// static
bool ScopedFXJSIsolateLocker::IsEnteredForCurrentThread(v8::Isolate* isolate) {
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  return g_fxjs_isolate_locker_depth > 0 && g_fxjs_isolate == isolate;
#else
  return g_fxjs_isolate_locker_depth > 0 && v8::Locker::IsLocked(isolate);
#endif
}
#endif  // defined(PDF_ENABLE_V8)
