// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcrt/scoped_legacy_embedder_callback.h"

#include <atomic>
#include <thread>
#include <vector>

#include "testing/gtest/include/gtest/gtest.h"

TEST(ScopedLegacyEmbedderCallbackTest, AllowsSameThreadReentry) {
  EXPECT_FALSE(ScopedLegacyEmbedderCallback::IsEnteredForCurrentThread());
  {
    ScopedLegacyEmbedderCallback outer;
    EXPECT_TRUE(ScopedLegacyEmbedderCallback::IsEnteredForCurrentThread());
    {
      ScopedLegacyEmbedderCallback inner;
      EXPECT_TRUE(ScopedLegacyEmbedderCallback::IsEnteredForCurrentThread());
    }
    EXPECT_TRUE(ScopedLegacyEmbedderCallback::IsEnteredForCurrentThread());
  }
  EXPECT_FALSE(ScopedLegacyEmbedderCallback::IsEnteredForCurrentThread());
}

TEST(ScopedLegacyEmbedderCallbackTest, SerializesDifferentThreads) {
  std::atomic<int> active_callbacks = 0;
  std::atomic<bool> saw_overlap = false;
  std::vector<std::thread> threads;
  for (int i = 0; i < 8; ++i) {
    threads.emplace_back([&active_callbacks, &saw_overlap] {
      for (int j = 0; j < 20; ++j) {
        ScopedLegacyEmbedderCallback callback_scope;
        if (active_callbacks.fetch_add(1, std::memory_order_acq_rel) != 0) {
          saw_overlap.store(true, std::memory_order_relaxed);
        }
        std::this_thread::yield();
        active_callbacks.fetch_sub(1, std::memory_order_acq_rel);
      }
    });
  }
  for (std::thread& thread : threads) {
    thread.join();
  }
  EXPECT_FALSE(saw_overlap.load(std::memory_order_relaxed));
}
