// Copyright 2019 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcrt/cfx_timer.h"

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
  MOCK_METHOD(int, SetTimer, (int32_t uElapse, TimerCallback lpTimerFunc));
  MOCK_METHOD(void, KillTimer, (int32_t nID));
};

class MockTimerCallback : public CFX_Timer::CallbackIface {
 public:
  MOCK_METHOD(void, OnTimerFired, ());
};

class ConcurrentTimerScheduler : public CFX_Timer::HandlerIface {
 public:
  int SetTimer(int32_t uElapse, TimerCallback lpTimerFunc) override {
    timer_id_ = 1001;
    callback_ = lpTimerFunc;
    return timer_id_;
  }

  void KillTimer(int32_t nID) override {
    if (timer_id_ == nID) {
      callback_ = nullptr;
    }
  }

  void Fire() {
    TimerCallback callback = callback_;
    if (callback) {
      callback(timer_id_);
    }
  }

 private:
  int32_t timer_id_ = CFX_Timer::HandlerIface::kInvalidTimerID;
  TimerCallback callback_ = nullptr;
};

class StaleTimerScheduler : public CFX_Timer::HandlerIface {
 public:
  int SetTimer(int32_t uElapse, TimerCallback lpTimerFunc) override {
    callback_ = lpTimerFunc;
    return 1001;
  }

  void KillTimer(int32_t nID) override {}

  void FireStaleCallback() { callback_(1001); }

 private:
  TimerCallback callback_ = nullptr;
};

class CountingTimerCallback : public CFX_Timer::CallbackIface {
 public:
  explicit CountingTimerCallback(std::atomic<int>* count) : count_(count) {}

  void OnTimerFired() override {
    count_->fetch_add(1, std::memory_order_relaxed);
  }

 private:
  std::atomic<int>* const count_;
};

}  // namespace

class CFXTimer : public testing::Test {
  void SetUp() override { CFX_Timer::InitializeGlobals(); }
  void TearDown() override { CFX_Timer::DestroyGlobals(); }
};

TEST(CFXTimerLifecycleTest, RequiresInitializedGlobals) {
  MockTimerScheduler scheduler;
  MockTimerCallback callback;

  EXPECT_DEATH_IF_SUPPORTED(
      { CFX_Timer timer(&scheduler, &callback, 100); }, "");
}

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST(CFXTimerLifecycleTest,
     DestructionAfterGlobalShutdownErasesThreadRegistration) {
  CFX_Timer::InitializeGlobals();
  std::atomic<int> callback_count = 0;
  std::promise<void> timer_created;
  std::future<void> timer_created_future = timer_created.get_future();
  std::promise<void> destroy_timer;
  std::future<void> destroy_timer_future = destroy_timer.get_future();
  std::promise<void> timer_destroyed;
  std::future<void> timer_destroyed_future = timer_destroyed.get_future();
  std::promise<void> trigger_stale_id;
  std::future<void> trigger_stale_id_future = trigger_stale_id.get_future();

  std::thread worker([&] {
    StaleTimerScheduler scheduler;
    CountingTimerCallback callback(&callback_count);
    auto timer = std::make_unique<CFX_Timer>(&scheduler, &callback, 100);
    timer_created.set_value();
    destroy_timer_future.wait();
    timer.reset();
    timer_destroyed.set_value();
    trigger_stale_id_future.wait();
    scheduler.FireStaleCallback();
  });

  EXPECT_EQ(std::future_status::ready,
            timer_created_future.wait_for(std::chrono::seconds(1)));
  CFX_Timer::DestroyGlobals();
  destroy_timer.set_value();
  EXPECT_EQ(std::future_status::ready,
            timer_destroyed_future.wait_for(std::chrono::seconds(1)));
  CFX_Timer::InitializeGlobals();
  trigger_stale_id.set_value();
  worker.join();
  CFX_Timer::DestroyGlobals();

  EXPECT_EQ(0, callback_count.load(std::memory_order_relaxed));
}
#endif  // PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS

TEST_F(CFXTimer, ValidTimers) {
  CFX_Timer::HandlerIface::TimerCallback fn1 = nullptr;
  CFX_Timer::HandlerIface::TimerCallback fn2 = nullptr;

  MockTimerScheduler scheduler;
  EXPECT_CALL(scheduler, SetTimer(100, _))
      .WillOnce(DoAll(SaveArg<1>(&fn1), Return(1001)));
  EXPECT_CALL(scheduler, SetTimer(200, _))
      .WillOnce(DoAll(SaveArg<1>(&fn2), Return(1002)));
  EXPECT_CALL(scheduler, KillTimer(1001));
  EXPECT_CALL(scheduler, KillTimer(1002));

  MockTimerCallback cb1;
  EXPECT_CALL(cb1, OnTimerFired()).Times(1);

  MockTimerCallback cb2;
  EXPECT_CALL(cb2, OnTimerFired()).Times(2);

  auto timer1 = std::make_unique<CFX_Timer>(&scheduler, &cb1, 100);
  auto timer2 = std::make_unique<CFX_Timer>(&scheduler, &cb2, 200);
  EXPECT_TRUE(timer1->HasValidID());
  EXPECT_TRUE(timer2->HasValidID());

  // Fire some timers.
  ASSERT_TRUE(fn1);
  ASSERT_TRUE(fn2);
  (*fn1)(1001);
  (*fn1)(1002);
  (*fn1)(1002);
}

TEST_F(CFXTimer, DuplicateTimerIDRejectsLaterTimer) {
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

  MockTimerCallback cb1;
  EXPECT_CALL(cb1, OnTimerFired()).Times(2);

  MockTimerCallback cb2;
  EXPECT_CALL(cb2, OnTimerFired()).Times(0);

  {
    auto timer1 = std::make_unique<CFX_Timer>(&scheduler1, &cb1, 100);
    ASSERT_TRUE(timer1->HasValidID());
    ASSERT_TRUE(fn1);
    {
      auto timer2 = std::make_unique<CFX_Timer>(&scheduler2, &cb2, 200);
      ASSERT_FALSE(timer2->HasValidID());
      ASSERT_TRUE(fn2);

      (*fn1)(1001);
    }

    (*fn1)(1001);
  }

  MockTimerScheduler scheduler3;
  EXPECT_CALL(scheduler3, SetTimer(300, _))
      .WillOnce(DoAll(SaveArg<1>(&fn3), Return(1001)));
  EXPECT_CALL(scheduler3, KillTimer(1001));

  MockTimerCallback cb3;
  EXPECT_CALL(cb3, OnTimerFired()).Times(1);

  auto timer3 = std::make_unique<CFX_Timer>(&scheduler3, &cb3, 300);
  ASSERT_TRUE(timer3->HasValidID());
  ASSERT_TRUE(fn3);
  (*fn3)(1001);
}

#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(CFXTimer, DuplicateTimerIDIsRejectedAcrossSerializedThreads) {
  std::atomic<int> callback_count = 0;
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
    CountingTimerCallback callback(&callback_count);
    CFX_Timer timer(&scheduler, &callback, 100);
    first_timer_valid.store(timer.HasValidID(), std::memory_order_relaxed);
    first_timer_created.set_value();
    second_timer_checked_future.wait();
    scheduler.Fire();
  });

  std::thread second_thread([&] {
    first_timer_created_future.wait();
    ConcurrentTimerScheduler scheduler;
    CountingTimerCallback callback(&callback_count);
    CFX_Timer timer(&scheduler, &callback, 100);
    second_timer_valid.store(timer.HasValidID(), std::memory_order_relaxed);
    second_timer_checked.set_value();
  });

  first_thread.join();
  second_thread.join();

  EXPECT_TRUE(first_timer_valid.load(std::memory_order_relaxed));
  EXPECT_FALSE(second_timer_valid.load(std::memory_order_relaxed));
  EXPECT_EQ(1, callback_count.load(std::memory_order_relaxed));
}
#endif  // !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)

TEST_F(CFXTimer, MisbehavingEmbedder) {
  CFX_Timer::HandlerIface::TimerCallback fn1 = nullptr;

  MockTimerScheduler scheduler;
  EXPECT_CALL(scheduler, SetTimer(100, _))
      .WillOnce(DoAll(SaveArg<1>(&fn1), Return(1001)));
  EXPECT_CALL(scheduler, KillTimer(1001));

  MockTimerCallback cb1;
  EXPECT_CALL(cb1, OnTimerFired()).Times(0);

  {
    auto timer1 = std::make_unique<CFX_Timer>(&scheduler, &cb1, 100);
    EXPECT_TRUE(timer1->HasValidID());

    // Fire callback with bad arguments.
    ASSERT_TRUE(fn1);
    (*fn1)(-1);
    (*fn1)(0);
    (*fn1)(1002);
  }

  // Fire callback against stale timer.
  (*fn1)(1001);
}

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(CFXTimer, IgnoresCallbacksOnDifferentThread) {
#else
TEST_F(CFXTimer, DispatchesSerializedCallbacksOnDifferentThread) {
#endif
  CFX_Timer::HandlerIface::TimerCallback fn = nullptr;

  MockTimerScheduler scheduler;
  EXPECT_CALL(scheduler, SetTimer(100, _))
      .WillOnce(DoAll(SaveArg<1>(&fn), Return(1001)));
  EXPECT_CALL(scheduler, KillTimer(1001));

  MockTimerCallback cb;
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  EXPECT_CALL(cb, OnTimerFired()).Times(1);
#else
  EXPECT_CALL(cb, OnTimerFired()).Times(2);
#endif

  auto timer = std::make_unique<CFX_Timer>(&scheduler, &cb, 100);
  ASSERT_TRUE(timer->HasValidID());
  ASSERT_TRUE(fn);

  std::thread other_thread([&]() { (*fn)(1001); });
  other_thread.join();

  (*fn)(1001);
}

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(CFXTimer, ConcurrentTimersCanReuseIDsAcrossThreads) {
  static constexpr int kThreadCount = 8;

  std::atomic<int> callback_count = 0;
  std::atomic<int> failures = 0;
  std::atomic<int> ready_threads = 0;
  std::promise<void> all_threads_ready;
  std::future<void> all_threads_ready_future = all_threads_ready.get_future();
  std::promise<void> start;
  std::shared_future<void> start_future = start.get_future().share();

  std::vector<std::thread> threads;
  threads.reserve(kThreadCount);
  for (int i = 0; i < kThreadCount; ++i) {
    threads.emplace_back([&callback_count, &failures, &ready_threads,
                          &all_threads_ready, start_future] {
      ConcurrentTimerScheduler scheduler;
      CountingTimerCallback callback(&callback_count);
      CFX_Timer timer(&scheduler, &callback, 100);
      if (!timer.HasValidID()) {
        failures.fetch_add(1, std::memory_order_relaxed);
      }
      if (ready_threads.fetch_add(1, std::memory_order_acq_rel) + 1 ==
          kThreadCount) {
        all_threads_ready.set_value();
      }
      start_future.wait();
      if (timer.HasValidID()) {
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
  EXPECT_EQ(kThreadCount, callback_count.load(std::memory_order_relaxed));
}
#endif  // PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS
