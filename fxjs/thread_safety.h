// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FXJS_THREAD_SAFETY_H_
#define FXJS_THREAD_SAFETY_H_

#if defined(PDF_ENABLE_V8)
#include <mutex>

#include "v8/include/v8-forward.h"
#include "v8/include/v8-locker.h"
#endif

#if defined(PDF_ENABLE_V8)
class ScopedFXJSIsolateLocker;
#endif

class ScopedFXJSRuntimeLock {
 public:
  ScopedFXJSRuntimeLock();
  ~ScopedFXJSRuntimeLock();

  static bool IsEnteredForCurrentThread();

  ScopedFXJSRuntimeLock(const ScopedFXJSRuntimeLock&) = delete;
  ScopedFXJSRuntimeLock& operator=(const ScopedFXJSRuntimeLock&) = delete;

 private:
#if defined(PDF_ENABLE_V8)
  std::unique_lock<std::recursive_mutex> lock_;
#endif
};

#if defined(PDF_ENABLE_V8)
class ScopedFXJSIsolateLocker {
 public:
  explicit ScopedFXJSIsolateLocker(v8::Isolate* isolate);
  ~ScopedFXJSIsolateLocker();

  // New entries acquire the isolate, then the runtime lock. In independent
  // document mode, a legacy callback may recurse only when both are already
  // held by the current thread.
  static bool CanEnter(v8::Isolate* isolate);
  static bool IsEnteredForCurrentThread(v8::Isolate* isolate);

  ScopedFXJSIsolateLocker(const ScopedFXJSIsolateLocker&) = delete;
  ScopedFXJSIsolateLocker& operator=(const ScopedFXJSIsolateLocker&) = delete;

 private:
  // Embedders may already hold the isolate locker when entering PDFium, so the
  // process-wide lock order is isolate, runtime, then legacy callback gate.
  v8::Locker locker_;
  ScopedFXJSRuntimeLock runtime_lock_;
};
#endif  // defined(PDF_ENABLE_V8)

#endif  // FXJS_THREAD_SAFETY_H_
