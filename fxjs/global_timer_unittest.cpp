// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/global_timer.h"

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <thread>
#include <vector>

#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

using testing::_;
using testing::DoAll;
using testing::Return;
using testing::SaveArg;

namespace {

class MockTimerScheduler : public CFX_Timer::HandlerIface {
 public:
  MOCK_METHOD(int32_t, SetTimer, (int32_t uElapse, TimerCallback lpTimerFunc));
  MOCK_METHOD(void, KillTimer, (int32_t nID));
};

class ConcurrentTimerScheduler : public CFX_Timer::HandlerIface {
 public:
  int32_t SetTimer(int32_t uElapse, TimerCallback lpTimerFunc) override {
    callback_ = lpTimerFunc;
    return 1001;
  }

  void KillTimer(int32_t nID) override {
    if (nID == 1001) {
      callback_ = nullptr;
    }
  }

  void Fire() {
    TimerCallback callback = callback_;
    if (callback) {
      callback(1001);
    }
  }

 private:
  TimerCallback callback_ = nullptr;
};

int g_timer_proc_count = 0;
int g_cancel_proc_count = 0;
std::atomic<int> g_concurrent_timer_proc_count = 0;

void CountTimerProc(GlobalTimer* timer) {
  ASSERT_TRUE(timer);
  ++g_timer_proc_count;
}

void CountCancelProc(GlobalTimer* timer) {
  ASSERT_TRUE(timer);
  ++g_cancel_proc_count;
}

void CountConcurrentTimerProc(GlobalTimer* timer) {
  ASSERT_TRUE(timer);
  g_concurrent_timer_proc_count.fetch_add(1, std::memory_order_relaxed);
}

}  // namespace

class GlobalTimerTest : public testing::Test {
 protected:
  void SetUp() override {
    GlobalTimer::InitializeGlobals();
    g_timer_proc_count = 0;
    g_cancel_proc_count = 0;
    g_concurrent_timer_proc_count.store(0, std::memory_order_relaxed);
  }

  void TearDown() override { GlobalTimer::DestroyGlobals(); }
};

TEST(GlobalTimerLifecycleTest, RequiresInitializedGlobals) {
  MockTimerScheduler scheduler;

  EXPECT_DEATH_IF_SUPPORTED(
      {
        GlobalTimer timer(&scheduler, CountTimerProc, CountCancelProc,
                          GlobalTimer::Type::kRepeating, WideString(), 100, 0);
      },
      "");
}

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST(GlobalTimerLifecycleTest,
     DestructionAfterGlobalShutdownErasesThreadRegistration) {
#else
TEST(GlobalTimerLifecycleTest,
     DestructionAfterGlobalShutdownAvoidsDestroyedRegistry) {
#endif
  GlobalTimer::InitializeGlobals();
  g_concurrent_timer_proc_count.store(0, std::memory_order_relaxed);
  std::promise<void> timer_created;
  std::future<void> timer_created_future = timer_created.get_future();
  std::promise<void> destroy_timer;
  std::future<void> destroy_timer_future = destroy_timer.get_future();
  std::promise<void> timer_destroyed;
  std::future<void> timer_destroyed_future = timer_destroyed.get_future();
  std::promise<void> trigger_stale_id;
  std::future<void> trigger_stale_id_future = trigger_stale_id.get_future();

  std::thread worker([&] {
    ConcurrentTimerScheduler scheduler;
    auto timer = std::make_unique<GlobalTimer>(
        &scheduler, CountConcurrentTimerProc, nullptr,
        GlobalTimer::Type::kRepeating, WideString(), 100, 0);
    timer_created.set_value();
    destroy_timer_future.wait();
    timer.reset();
    timer_destroyed.set_value();
    trigger_stale_id_future.wait();
    GlobalTimer::Trigger(1001);
  });

  EXPECT_EQ(std::future_status::ready,
            timer_created_future.wait_for(std::chrono::seconds(1)));
  GlobalTimer::DestroyGlobals();
  destroy_timer.set_value();
  EXPECT_EQ(std::future_status::ready,
            timer_destroyed_future.wait_for(std::chrono::seconds(1)));
  GlobalTimer::InitializeGlobals();
  trigger_stale_id.set_value();
  worker.join();
  GlobalTimer::DestroyGlobals();

  EXPECT_EQ(0, g_concurrent_timer_proc_count.load(std::memory_order_relaxed));
}

TEST_F(GlobalTimerTest, DuplicateTimerIDRejectsLaterTimer) {
  CFX_Timer::HandlerIface::TimerCallback fn1 = nullptr;
  CFX_Timer::HandlerIface::TimerCallback fn2 = nullptr;
  CFX_Timer::HandlerIface::TimerCallback fn3 = nullptr;

  MockTimerScheduler scheduler1;
  EXPECT_CALL(scheduler1, SetTimer(100, _))
      .WillOnce(DoAll(SaveArg<1>(&fn1), Return(1001)));
  EXPECT_CALL(scheduler1, KillTimer(1001));

  MockTimerScheduler scheduler2;
  EXPECT_CALL(scheduler2, SetTimer(200, _))
      .WillOnce(DoAll(SaveArg<1>(&fn2), Return(1001)));
  EXPECT_CALL(scheduler2, KillTimer(1001));

  {
    auto timer1 = std::make_unique<GlobalTimer>(
        &scheduler1, CountTimerProc, CountCancelProc,
        GlobalTimer::Type::kRepeating, WideString(), 100, 0);
    ASSERT_NE(CFX_Timer::HandlerIface::kInvalidTimerID, timer1->GetTimerID());
    ASSERT_TRUE(fn1);

    {
      auto timer2 = std::make_unique<GlobalTimer>(
          &scheduler2, CountTimerProc, CountCancelProc,
          GlobalTimer::Type::kRepeating, WideString(), 200, 0);
      ASSERT_EQ(CFX_Timer::HandlerIface::kInvalidTimerID, timer2->GetTimerID());
      ASSERT_TRUE(fn2);

      (*fn1)(1001);
      GlobalTimer::Cancel(timer1->GetTimerID(), timer1->GetTimerGeneration());
      EXPECT_EQ(1, g_timer_proc_count);
      EXPECT_EQ(1, g_cancel_proc_count);
    }

    (*fn1)(1001);
    EXPECT_EQ(2, g_timer_proc_count);
    EXPECT_EQ(1, g_cancel_proc_count);
  }

  MockTimerScheduler scheduler3;
  EXPECT_CALL(scheduler3, SetTimer(300, _))
      .WillOnce(DoAll(SaveArg<1>(&fn3), Return(1001)));
  EXPECT_CALL(scheduler3, KillTimer(1001));

  auto timer3 = std::make_unique<GlobalTimer>(
      &scheduler3, CountTimerProc, CountCancelProc,
      GlobalTimer::Type::kRepeating, WideString(), 300, 0);
  ASSERT_NE(CFX_Timer::HandlerIface::kInvalidTimerID, timer3->GetTimerID());
  ASSERT_TRUE(fn3);

  (*fn3)(1001);
  EXPECT_EQ(3, g_timer_proc_count);
  EXPECT_EQ(1, g_cancel_proc_count);
}

#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(GlobalTimerTest, DuplicateTimerIDIsRejectedAcrossSerializedThreads) {
  std::atomic<bool> first_timer_valid = false;
  std::atomic<bool> second_timer_valid = true;
  std::promise<void> first_timer_created;
  std::future<void> first_timer_created_future =
      first_timer_created.get_future();
  std::promise<void> second_timer_checked;
  std::future<void> second_timer_checked_future =
      second_timer_checked.get_future();

  std::thread first_thread([&] {
    ConcurrentTimerScheduler scheduler;
    GlobalTimer timer(&scheduler, CountConcurrentTimerProc, nullptr,
                      GlobalTimer::Type::kRepeating, WideString(), 100, 0);
    first_timer_valid.store(
        timer.GetTimerID() != CFX_Timer::HandlerIface::kInvalidTimerID,
        std::memory_order_relaxed);
    first_timer_created.set_value();
    second_timer_checked_future.wait();
    scheduler.Fire();
  });

  std::thread second_thread([&] {
    first_timer_created_future.wait();
    ConcurrentTimerScheduler scheduler;
    GlobalTimer timer(&scheduler, CountConcurrentTimerProc, nullptr,
                      GlobalTimer::Type::kRepeating, WideString(), 100, 0);
    second_timer_valid.store(
        timer.GetTimerID() != CFX_Timer::HandlerIface::kInvalidTimerID,
        std::memory_order_relaxed);
    second_timer_checked.set_value();
  });

  first_thread.join();
  second_thread.join();

  EXPECT_TRUE(first_timer_valid.load(std::memory_order_relaxed));
  EXPECT_FALSE(second_timer_valid.load(std::memory_order_relaxed));
  EXPECT_EQ(1, g_concurrent_timer_proc_count.load(std::memory_order_relaxed));
}
#endif  // !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)

TEST_F(GlobalTimerTest, StaleGenerationDoesNotCancelReusedTimerID) {
  CFX_Timer::HandlerIface::TimerCallback fn1 = nullptr;
  CFX_Timer::HandlerIface::TimerCallback fn2 = nullptr;

  MockTimerScheduler scheduler;
  EXPECT_CALL(scheduler, SetTimer(100, _))
      .WillOnce(DoAll(SaveArg<1>(&fn1), Return(1001)));
  EXPECT_CALL(scheduler, SetTimer(200, _))
      .WillOnce(DoAll(SaveArg<1>(&fn2), Return(1001)));
  EXPECT_CALL(scheduler, KillTimer(1001)).Times(2);

  uint64_t stale_generation = 0;
  {
    auto timer1 = std::make_unique<GlobalTimer>(
        &scheduler, CountTimerProc, CountCancelProc,
        GlobalTimer::Type::kRepeating, WideString(), 100, 0);
    ASSERT_NE(CFX_Timer::HandlerIface::kInvalidTimerID, timer1->GetTimerID());
    stale_generation = timer1->GetTimerGeneration();
    ASSERT_NE(0u, stale_generation);
  }

  auto timer2 = std::make_unique<GlobalTimer>(
      &scheduler, CountTimerProc, CountCancelProc,
      GlobalTimer::Type::kRepeating, WideString(), 200, 0);
  ASSERT_NE(CFX_Timer::HandlerIface::kInvalidTimerID, timer2->GetTimerID());
  ASSERT_NE(stale_generation, timer2->GetTimerGeneration());
  ASSERT_TRUE(fn1);
  ASSERT_TRUE(fn2);

  GlobalTimer::Cancel(timer2->GetTimerID(), stale_generation);
  EXPECT_EQ(0, g_timer_proc_count);
  EXPECT_EQ(0, g_cancel_proc_count);

  GlobalTimer::Cancel(timer2->GetTimerID(), timer2->GetTimerGeneration());
  EXPECT_EQ(0, g_timer_proc_count);
  EXPECT_EQ(1, g_cancel_proc_count);
}

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(GlobalTimerTest, ConcurrentTimersCanReuseIDsAcrossThreads) {
  static constexpr int kThreadCount = 8;

  std::atomic<int> failures = 0;
  std::atomic<int> ready_threads = 0;
  std::promise<void> all_threads_ready;
  std::future<void> all_threads_ready_future = all_threads_ready.get_future();
  std::promise<void> start;
  std::shared_future<void> start_future = start.get_future().share();
  std::vector<std::thread> threads;
  threads.reserve(kThreadCount);
  for (int i = 0; i < kThreadCount; ++i) {
    threads.emplace_back([&failures, &ready_threads, &all_threads_ready,
                          start_future] {
      ConcurrentTimerScheduler scheduler;
      GlobalTimer timer(&scheduler, CountConcurrentTimerProc, nullptr,
                        GlobalTimer::Type::kRepeating, WideString(), 100, 0);
      if (timer.GetTimerID() == CFX_Timer::HandlerIface::kInvalidTimerID) {
        failures.fetch_add(1, std::memory_order_relaxed);
      }
      if (ready_threads.fetch_add(1, std::memory_order_acq_rel) + 1 ==
          kThreadCount) {
        all_threads_ready.set_value();
      }
      start_future.wait();
      if (timer.GetTimerID() != CFX_Timer::HandlerIface::kInvalidTimerID) {
        scheduler.Fire();
      }
    });
  }
  EXPECT_EQ(std::future_status::ready,
            all_threads_ready_future.wait_for(std::chrono::seconds(1)));
  start.set_value();
  for (std::thread& thread : threads) {
    thread.join();
  }

  EXPECT_EQ(0, failures.load(std::memory_order_relaxed));
  EXPECT_EQ(kThreadCount,
            g_concurrent_timer_proc_count.load(std::memory_order_relaxed));
}
#endif  // PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(GlobalTimerTest, IgnoresCallbackOnDifferentThread) {
#else
TEST_F(GlobalTimerTest, DispatchesSerializedCallbackOnDifferentThread) {
#endif
  CFX_Timer::HandlerIface::TimerCallback fn = nullptr;

  MockTimerScheduler scheduler;
  EXPECT_CALL(scheduler, SetTimer(100, _))
      .WillOnce(DoAll(SaveArg<1>(&fn), Return(1001)));
  EXPECT_CALL(scheduler, KillTimer(1001));

  auto timer = std::make_unique<GlobalTimer>(
      &scheduler, CountTimerProc, CountCancelProc,
      GlobalTimer::Type::kRepeating, WideString(), 100, 0);
  ASSERT_NE(CFX_Timer::HandlerIface::kInvalidTimerID, timer->GetTimerID());
  ASSERT_TRUE(fn);

  std::thread other_thread([&]() { (*fn)(1001); });
  other_thread.join();
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  EXPECT_EQ(0, g_timer_proc_count);
#else
  EXPECT_EQ(1, g_timer_proc_count);
#endif

  (*fn)(1001);
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  EXPECT_EQ(1, g_timer_proc_count);
#else
  EXPECT_EQ(2, g_timer_proc_count);
#endif
}
