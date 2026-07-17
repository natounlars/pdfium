// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/thread_safety.h"

#include <chrono>
#include <future>
#include <memory>
#include <thread>

#include "core/fxcrt/scoped_legacy_embedder_callback.h"
#include "fxjs/cfx_v8_array_buffer_allocator.h"
#include "testing/fxv8_unittest.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "v8/include/v8-isolate.h"
#include "v8/include/v8-locker.h"

class FXJSThreadSafetyTest : public FXV8UnitTest {};

TEST_F(FXJSThreadSafetyTest, AcquiresIsolateLockerBeforeRuntimeLock) {
  std::promise<void> isolate_lock_attempted;
  std::future<void> isolate_lock_attempted_future =
      isolate_lock_attempted.get_future();
  std::promise<void> isolate_lock_acquired;
  std::future<void> isolate_lock_acquired_future =
      isolate_lock_acquired.get_future();

  std::thread isolate_thread([&]() {
    isolate_lock_attempted.set_value();
    ScopedFXJSIsolateLocker isolate_locker(isolate());
    isolate_lock_acquired.set_value();
  });

  isolate_lock_attempted_future.wait();
  EXPECT_EQ(std::future_status::timeout, isolate_lock_acquired_future.wait_for(
                                             std::chrono::milliseconds(100)));

  std::promise<void> runtime_lock_acquired;
  std::future<void> runtime_lock_acquired_future =
      runtime_lock_acquired.get_future();
  std::thread runtime_thread([&]() {
    ScopedFXJSRuntimeLock runtime_lock;
    runtime_lock_acquired.set_value();
  });

  EXPECT_EQ(std::future_status::ready,
            runtime_lock_acquired_future.wait_for(std::chrono::seconds(1)));

  locker_.reset();
  isolate_thread.join();
  runtime_thread.join();
  locker_ = std::make_unique<v8::Locker>(isolate());

  EXPECT_EQ(std::future_status::ready,
            isolate_lock_acquired_future.wait_for(std::chrono::seconds(0)));
}

TEST_F(FXJSThreadSafetyTest, AllowsEmbedderHeldIsolateOnNormalEntry) {
  EXPECT_TRUE(ScopedFXJSIsolateLocker::CanEnter(isolate()));
  ScopedFXJSIsolateLocker isolate_locker(isolate());
  EXPECT_TRUE(ScopedFXJSIsolateLocker::IsEnteredForCurrentThread(isolate()));
  EXPECT_TRUE(ScopedFXJSRuntimeLock::IsEnteredForCurrentThread());
}

TEST_F(FXJSThreadSafetyTest, AllowsLegacyCallbackReentryFromFXJSScope) {
  ScopedFXJSIsolateLocker outer_isolate_locker(isolate());
  ScopedLegacyEmbedderCallback callback_gate;

  ASSERT_TRUE(ScopedFXJSIsolateLocker::CanEnter(isolate()));
  ScopedFXJSIsolateLocker inner_isolate_locker(isolate());
  EXPECT_TRUE(ScopedFXJSIsolateLocker::IsEnteredForCurrentThread(isolate()));
  EXPECT_TRUE(ScopedFXJSRuntimeLock::IsEnteredForCurrentThread());
}

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(FXJSThreadSafetyTest, RejectsGateToRuntimeEdgeAcrossDifferentIsolates) {
  auto second_allocator = std::make_unique<CFX_V8ArrayBufferAllocator>();
  v8::Isolate::CreateParams params;
  params.array_buffer_allocator = second_allocator.get();
  std::unique_ptr<v8::Isolate, FXV8UnitTest::V8IsolateDeleter> second_isolate(
      v8::Isolate::New(params));

  std::promise<void> fxjs_scope_acquired;
  std::future<void> fxjs_scope_acquired_future =
      fxjs_scope_acquired.get_future();
  std::promise<void> load_gate_acquired;
  std::future<void> load_gate_acquired_future = load_gate_acquired.get_future();
  std::promise<void> provider_gate_attempted;
  std::future<void> provider_gate_attempted_future =
      provider_gate_attempted.get_future();
  std::promise<void> provider_callback_completed;
  std::future<void> provider_callback_completed_future =
      provider_callback_completed.get_future();
  std::promise<bool> load_entry_rejected;
  std::future<bool> load_entry_rejected_future =
      load_entry_rejected.get_future();

  locker_.reset();
  std::thread provider_thread([&]() {
    ScopedFXJSIsolateLocker isolate_locker(isolate());
    fxjs_scope_acquired.set_value();
    load_gate_acquired_future.wait();

    provider_gate_attempted.set_value();
    ScopedLegacyEmbedderCallback provider_callback_gate;
    provider_callback_completed.set_value();
  });
  std::thread load_thread([&]() {
    v8::Locker different_isolate_locker(second_isolate.get());
    fxjs_scope_acquired_future.wait();
    ScopedLegacyEmbedderCallback load_callback_gate;
    load_gate_acquired.set_value();
    provider_gate_attempted_future.wait();

    load_entry_rejected.set_value(
        !ScopedFXJSIsolateLocker::CanEnter(second_isolate.get()));
  });

  EXPECT_TRUE(load_entry_rejected_future.get());
  EXPECT_EQ(
      std::future_status::ready,
      provider_callback_completed_future.wait_for(std::chrono::seconds(1)));
  load_thread.join();
  provider_thread.join();
  locker_ = std::make_unique<v8::Locker>(isolate());
}

TEST_F(FXJSThreadSafetyTest, RejectsLegacyCallbackEntryWithoutFXJSScope) {
  locker_.reset();
  ScopedLegacyEmbedderCallback callback_gate;
  EXPECT_FALSE(ScopedFXJSIsolateLocker::CanEnter(isolate()));
  EXPECT_DEATH_IF_SUPPORTED(
      { ScopedFXJSIsolateLocker isolate_locker(isolate()); }, "");
  locker_ = std::make_unique<v8::Locker>(isolate());
}

TEST_F(FXJSThreadSafetyTest, RejectsLegacyCallbackEntryWithPreheldLocker) {
  ScopedLegacyEmbedderCallback callback_gate;
  EXPECT_FALSE(ScopedFXJSIsolateLocker::CanEnter(isolate()));
  EXPECT_DEATH_IF_SUPPORTED(
      { ScopedFXJSIsolateLocker isolate_locker(isolate()); }, "");
}

TEST_F(FXJSThreadSafetyTest, RejectsRuntimeEntryFromLegacyCallback) {
  ScopedLegacyEmbedderCallback callback_gate;
  EXPECT_DEATH_IF_SUPPORTED({ ScopedFXJSRuntimeLock runtime_lock; }, "");
}

TEST_F(FXJSThreadSafetyTest, RejectsNestedEntryWhileIsolateIsUnlocked) {
#if defined(THREAD_SANITIZER)
  GTEST_SKIP() << "Intentionally creates the prohibited runtime-to-isolate "
                  "lock edge that TSan reports.";
#else
  ScopedFXJSIsolateLocker isolate_locker(isolate());
  {
    // Deliberately violate the public contract to verify that same-thread
    // nested entry still fails closed. Cross-thread safety relies on embedders
    // not creating an Unlocker while a PDFium V8 scope is active.
    v8::Unlocker isolate_unlocker(isolate());
    EXPECT_FALSE(ScopedFXJSIsolateLocker::CanEnter(isolate()));
  }
  EXPECT_TRUE(ScopedFXJSIsolateLocker::CanEnter(isolate()));
#endif
}
#else
TEST_F(FXJSThreadSafetyTest,
       AllowsLegacyCallbackReentryWhenLockerPredatesCallback) {
  ScopedLegacyEmbedderCallback callback_gate;

  ASSERT_TRUE(ScopedFXJSIsolateLocker::CanEnter(isolate()));
  ScopedFXJSIsolateLocker isolate_locker(isolate());
  EXPECT_TRUE(ScopedFXJSIsolateLocker::IsEnteredForCurrentThread(isolate()));
  EXPECT_TRUE(ScopedFXJSRuntimeLock::IsEnteredForCurrentThread());
}

TEST_F(FXJSThreadSafetyTest, AllowsLegacyCallbackEntryWithoutFXJSScope) {
  locker_.reset();
  ScopedLegacyEmbedderCallback callback_gate;

  ASSERT_TRUE(ScopedFXJSIsolateLocker::CanEnter(isolate()));
  ScopedFXJSIsolateLocker isolate_locker(isolate());
  EXPECT_TRUE(ScopedFXJSRuntimeLock::IsEnteredForCurrentThread());
}

TEST_F(FXJSThreadSafetyTest, AllowsRuntimeEntryFromLegacyCallback) {
  ScopedLegacyEmbedderCallback callback_gate;
  ScopedFXJSRuntimeLock runtime_lock;
  EXPECT_TRUE(ScopedFXJSRuntimeLock::IsEnteredForCurrentThread());
}

TEST_F(FXJSThreadSafetyTest, AllowsNestedDifferentIsolates) {
  auto second_allocator = std::make_unique<CFX_V8ArrayBufferAllocator>();
  v8::Isolate::CreateParams params;
  params.array_buffer_allocator = second_allocator.get();
  std::unique_ptr<v8::Isolate, FXV8UnitTest::V8IsolateDeleter> second_isolate(
      v8::Isolate::New(params));

  ScopedFXJSIsolateLocker first_locker(isolate());
  ScopedFXJSIsolateLocker second_locker(second_isolate.get());
  EXPECT_TRUE(ScopedFXJSRuntimeLock::IsEnteredForCurrentThread());
}
#endif
