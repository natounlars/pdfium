// Copyright 2021 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "xfa/fxfa/parser/cxfa_timezoneprovider.h"

#include <atomic>
#include <thread>
#include <vector>

#include "testing/gtest/include/gtest/gtest.h"
#include "testing/scoped_set_tz.h"

TEST(CXFATimeZoneProviderTest, ConcurrentConstruction) {
  ScopedSetTZ scoped_set_tz("UTC");

  static constexpr int kThreadCount = 8;
  std::atomic<int> ready_threads = 0;
  std::atomic<bool> start = false;
  std::vector<int> time_zones(kThreadCount);
  std::vector<std::thread> threads;
  threads.reserve(kThreadCount);

  for (int i = 0; i < kThreadCount; ++i) {
    threads.emplace_back([&ready_threads, &start, &time_zones, i]() {
      ready_threads.fetch_add(1, std::memory_order_release);
      while (!start.load(std::memory_order_acquire)) {
        std::this_thread::yield();
      }
      time_zones[i] = CXFA_TimeZoneProvider().GetTimeZoneInMinutes();
    });
  }

  while (ready_threads.load(std::memory_order_acquire) != kThreadCount) {
    std::this_thread::yield();
  }
  start.store(true, std::memory_order_release);

  for (std::thread& thread : threads) {
    thread.join();
  }
  for (int time_zone : time_zones) {
    EXPECT_EQ(0, time_zone);
  }
}

TEST(CXFATimeZoneProviderTest, HourOffsets) {
  {
    ScopedSetTZ scoped_set_tz("UTC");
    EXPECT_EQ(0, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
  {
    ScopedSetTZ scoped_set_tz("UTC+1");
    EXPECT_EQ(-60, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
  {
    ScopedSetTZ scoped_set_tz("UTC-1");
    EXPECT_EQ(60, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
  {
    ScopedSetTZ scoped_set_tz("UTC+14");
    EXPECT_EQ(-840, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
  {
    ScopedSetTZ scoped_set_tz("UTC-14");
    EXPECT_EQ(840, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
}

TEST(CXFATimeZoneProviderTest, HalfHourOffsets) {
  {
    ScopedSetTZ scoped_set_tz("UTC+0:30");
    EXPECT_EQ(-30, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
  {
    ScopedSetTZ scoped_set_tz("UTC-0:30");
    EXPECT_EQ(30, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
  {
    ScopedSetTZ scoped_set_tz("UTC+1:30");
    EXPECT_EQ(-90, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
  {
    ScopedSetTZ scoped_set_tz("UTC-1:30");
    EXPECT_EQ(90, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
  {
    ScopedSetTZ scoped_set_tz("UTC+9:30");
    EXPECT_EQ(-570, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
  {
    ScopedSetTZ scoped_set_tz("UTC-9:30");
    EXPECT_EQ(570, CXFA_TimeZoneProvider().GetTimeZoneInMinutes());
  }
}
