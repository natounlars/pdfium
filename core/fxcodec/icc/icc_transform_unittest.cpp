// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/icc/icc_transform.h"

#include <math.h>
#include <stdint.h>

#include <array>
#include <atomic>
#include <memory>
#include <thread>
#include <vector>

#include "testing/gtest/include/gtest/gtest.h"

namespace fxcodec {
namespace {

std::vector<uint8_t> CreateSRGBProfileBytes() {
  cmsHPROFILE profile = cmsCreate_sRGBProfile();
  if (!profile) {
    return {};
  }

  cmsUInt32Number profile_size = 0;
  if (!cmsSaveProfileToMem(profile, nullptr, &profile_size)) {
    cmsCloseProfile(profile);
    return {};
  }

  std::vector<uint8_t> profile_bytes(profile_size);
  if (!cmsSaveProfileToMem(profile, profile_bytes.data(), &profile_size)) {
    cmsCloseProfile(profile);
    return {};
  }

  cmsCloseProfile(profile);
  profile_bytes.resize(profile_size);
  return profile_bytes;
}

}  // namespace

TEST(IccTransformTest, ConcurrentCreateTranslateDestroy) {
  static constexpr int kThreadCount = 8;
  static constexpr int kIterations = 50;

  const std::vector<uint8_t> profile_bytes = CreateSRGBProfileBytes();
  ASSERT_FALSE(profile_bytes.empty());

  std::atomic<int> ready_threads = 0;
  std::atomic<bool> start = false;
  std::atomic<int> failures = 0;
  std::vector<std::thread> threads;
  threads.reserve(kThreadCount);

  for (int i = 0; i < kThreadCount; ++i) {
    threads.emplace_back([&profile_bytes, &ready_threads, &start, &failures]() {
      ++ready_threads;
      while (!start.load(std::memory_order_acquire)) {
      }

      for (int iteration = 0; iteration < kIterations; ++iteration) {
        std::unique_ptr<IccTransform> transform =
            IccTransform::CreateTransformSRGB(profile_bytes);
        if (!transform || transform->components() != 3 ||
            !transform->IsNormal()) {
          ++failures;
          return;
        }

        constexpr std::array<float, 3> kFloatSrc = {0.25f, 0.5f, 0.75f};
        std::array<float, 3> float_dest = {};
        transform->Translate(kFloatSrc, float_dest);
        for (float value : float_dest) {
          if (!isfinite(value) || value < 0.0f || value > 1.0f) {
            ++failures;
            return;
          }
        }

        constexpr std::array<uint8_t, 6> kScanlineSrc = {0,   64,  255,
                                                         255, 128, 0};
        std::array<uint8_t, 6> scanline_dest = {};
        transform->TranslateScanline(scanline_dest, kScanlineSrc, 2);
        if (scanline_dest == std::array<uint8_t, 6>()) {
          ++failures;
          return;
        }
      }
    });
  }

  while (ready_threads.load(std::memory_order_acquire) != kThreadCount) {
  }
  start.store(true, std::memory_order_release);

  for (std::thread& thread : threads) {
    thread.join();
  }

  EXPECT_EQ(0, failures.load());
}

}  // namespace fxcodec
