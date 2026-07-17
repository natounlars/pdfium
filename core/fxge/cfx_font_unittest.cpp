// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/cfx_font.h"

#include <array>
#include <atomic>
#include <chrono>
#include <future>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "core/fxcrt/observed_ptr.h"
#include "core/fxge/cfx_face.h"
#include "core/fxge/cfx_glyphcache.h"
#include "core/fxge/cfx_threadfontcontext.h"
#include "core/fxge/freetype/fx_freetype.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/utils/file_util.h"
#include "testing/utils/path_service.h"

TEST(CfxFontTest, GetCharCodesAndIndices) {
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());

  CFX_Font font;
  ASSERT_TRUE(font.LoadFaceZeroFromSpan(bytes, /*force_vertical=*/false, 0));

  auto results = font.GetCharCodesAndIndices(0xffff);
  ASSERT_EQ(278u, results.size());
  EXPECT_EQ(CharCodeAndIndex(32, 3), results[0]);
  EXPECT_EQ(CharCodeAndIndex(33, 4), results[1]);
  EXPECT_EQ(CharCodeAndIndex(65279, 245), results[277]);
}

TEST(CfxFontTest, FontsSharingFaceReuseGlyphCache) {
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());

  CFX_Font first_font;
  ASSERT_TRUE(
      first_font.LoadFaceZeroFromSpan(bytes, /*force_vertical=*/false, 0));
  CFX_Font second_font;
  ASSERT_TRUE(second_font.LoadFace(first_font.GetFace(), /*object_tag=*/0));

  RetainPtr<CFX_GlyphCache> first_cache = first_font.GetOrCreateGlyphCache();
  RetainPtr<CFX_GlyphCache> second_cache = second_font.GetOrCreateGlyphCache();
  EXPECT_EQ(first_cache.Get(), second_cache.Get());
}

TEST(CfxFontTest, ReturnedGlyphCacheDoesNotBecomeOrphaned) {
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());

  RetainPtr<CFX_GlyphCache> cache;
  ObservedPtr<CFX_GlyphCache> observed_cache;
  {
    CFX_Font font;
    ASSERT_TRUE(font.LoadFaceZeroFromSpan(bytes, /*force_vertical=*/false, 0));
    cache = font.GetOrCreateGlyphCache();
    ASSERT_TRUE(cache);
    observed_cache.Reset(cache.Get());
  }

  EXPECT_TRUE(observed_cache);
  cache.Reset();
  EXPECT_FALSE(observed_cache);
}

TEST(CfxFontTest, FaceRecreatesGlyphCacheAfterLastCacheReference) {
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());

  RetainPtr<CFX_Face> face;
  ObservedPtr<CFX_GlyphCache> old_cache;
  {
    CFX_Font font;
    ASSERT_TRUE(font.LoadFaceZeroFromSpan(bytes, /*force_vertical=*/false, 0));
    face = font.GetFace();
    RetainPtr<CFX_GlyphCache> cache = font.GetOrCreateGlyphCache();
    old_cache.Reset(cache.Get());
  }
  ASSERT_TRUE(face);
  ASSERT_FALSE(old_cache);

  CFX_Font replacement_font;
  ASSERT_TRUE(replacement_font.LoadFace(face, /*object_tag=*/0));
  RetainPtr<CFX_GlyphCache> replacement_cache =
      replacement_font.GetOrCreateGlyphCache();
  ASSERT_TRUE(replacement_cache);
  EXPECT_EQ(replacement_cache, replacement_font.GetOrCreateGlyphCache());
}

TEST(CfxFontTest, FreeTypeLibraryFollowsThreadingMode) {
  static constexpr int kThreadCount = 4;

  RetainPtr<CFX_FTLibrary> main_library = GetThreadLocalFTLibrary();
  ASSERT_TRUE(main_library);

  std::atomic<int> ready_threads = 0;
  std::promise<void> all_threads_ready;
  std::future<void> all_threads_ready_future = all_threads_ready.get_future();
  std::promise<void> start;
  std::shared_future<void> start_future = start.get_future().share();
  std::array<RetainPtr<CFX_FTLibrary>, kThreadCount> thread_libraries;
  std::array<bool, kThreadCount> stable_within_thread = {};
  std::mutex default_api_mutex;
  std::vector<std::thread> threads;
  threads.reserve(kThreadCount);

  for (int i = 0; i < kThreadCount; ++i) {
    threads.emplace_back([i, &ready_threads, &all_threads_ready, start_future,
                          &thread_libraries, &stable_within_thread,
                          &default_api_mutex]() {
      if (ready_threads.fetch_add(1, std::memory_order_acq_rel) + 1 ==
          kThreadCount) {
        all_threads_ready.set_value();
      }
      start_future.wait();

      std::unique_lock<std::mutex> default_api_lock(default_api_mutex,
                                                    std::defer_lock);
#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
      default_api_lock.lock();
#endif
      RetainPtr<CFX_FTLibrary> first = GetThreadLocalFTLibrary();
      RetainPtr<CFX_FTLibrary> second = GetThreadLocalFTLibrary();
      thread_libraries[i] = first;
      stable_within_thread[i] = first.Get() == second.Get();
    });
  }

  EXPECT_EQ(std::future_status::ready,
            all_threads_ready_future.wait_for(std::chrono::seconds(1)));
  start.set_value();

  for (std::thread& thread : threads) {
    thread.join();
  }

  for (int i = 0; i < kThreadCount; ++i) {
    EXPECT_TRUE(stable_within_thread[i]);
    ASSERT_TRUE(thread_libraries[i]);
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
    EXPECT_TRUE(thread_libraries[i]->HasOneRef());
    EXPECT_NE(main_library.Get(), thread_libraries[i].Get());
    for (int j = i + 1; j < kThreadCount; ++j) {
      EXPECT_NE(thread_libraries[i].Get(), thread_libraries[j].Get());
    }
#else
    EXPECT_EQ(main_library.Get(), thread_libraries[i].Get());
#endif
  }
}

TEST(CfxFontTest, ResetThreadFontContextRecreatesFreeTypeLibrary) {
  RetainPtr<CFX_FTLibrary> first = GetThreadLocalFTLibrary();
  ASSERT_TRUE(first);

  CFX_ThreadFontContext::ResetForCurrentThread();

  RetainPtr<CFX_FTLibrary> second = GetThreadLocalFTLibrary();
  ASSERT_TRUE(second);
  EXPECT_NE(first.Get(), second.Get());
}

TEST(CfxFontTest, QuietPointResetInvalidatesOtherThreadContext) {
  std::promise<void> context_ready;
  std::future<void> context_ready_future = context_ready.get_future();
  std::promise<void> resume_thread;
  std::future<void> resume_thread_future = resume_thread.get_future();
  RetainPtr<CFX_FTLibrary> first;
  RetainPtr<CFX_FTLibrary> second;

  std::thread thread([&] {
    first = GetThreadLocalFTLibrary();
    context_ready.set_value();
    resume_thread_future.wait();
    second = GetThreadLocalFTLibrary();
  });

  EXPECT_EQ(std::future_status::ready,
            context_ready_future.wait_for(std::chrono::seconds(1)));
  CFX_ThreadFontContext::ResetAtQuietPoint();
  resume_thread.set_value();
  thread.join();

  ASSERT_TRUE(first);
  ASSERT_TRUE(second);
  EXPECT_NE(first.Get(), second.Get());
}
