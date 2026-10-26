// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcrt/autorestorer.h"

#include <memory>
#include <utility>

#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/unowned_ptr.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/pseudo_retainable.h"

TEST(fxcrt, AutoRestorer) {
  int x = 5;
  {
    AutoRestorer<int> restorer(&x);
    x = 6;
    EXPECT_EQ(6, x);
  }
  EXPECT_EQ(5, x);
  {
    AutoRestorer<int> restorer(&x, 7);
    EXPECT_EQ(7, x);
  }
  EXPECT_EQ(5, x);
}

TEST(fxcrt, AutoRestorerNoOp) {
  int x = 5;
  {
    AutoRestorer<int> restorer(&x);
    EXPECT_EQ(5, x);
  }
  EXPECT_EQ(5, x);
}

TEST(fxcrt, AutoRestorerAbandon) {
  int x = 5;
  {
    AutoRestorer<int> restorer(&x, 6);
    EXPECT_EQ(6, x);
    restorer.AbandonRestoration();
  }
  EXPECT_EQ(6, x);
}

TEST(fxcrt, AutoRestorerUnownedPtr) {
  int x = 5;
  int y = 6;
  UnownedPtr<int> ptr(&x);
  {
    AutoRestorer<UnownedPtr<int>> restorer(&ptr);
    ptr = &y;
    EXPECT_EQ(&y, ptr);
  }
  EXPECT_EQ(&x, ptr);
}

TEST(fxcrt, AutoRestorerUnownedNoOp) {
  int x = 5;
  UnownedPtr<int> ptr(&x);
  {
    AutoRestorer<UnownedPtr<int>> restorer(&ptr);
    EXPECT_EQ(&x, ptr);
  }
  EXPECT_EQ(&x, ptr);
}

TEST(fxcrt, AutoRestorerUnownedPtrAbandon) {
  int x = 5;
  int y = 6;
  UnownedPtr<int> ptr(&x);
  {
    AutoRestorer<UnownedPtr<int>> restorer(&ptr);
    ptr = &y;
    EXPECT_EQ(&y, ptr);
    restorer.AbandonRestoration();
  }
  EXPECT_EQ(&y, ptr);
}

TEST(fxcrt, AutoRestorerRetainPtr) {
  PseudoRetainable obj1;
  PseudoRetainable obj2;
  RetainPtr<PseudoRetainable> ptr(&obj1);
  EXPECT_EQ(1, obj1.retain_count());
  EXPECT_EQ(0, obj1.release_count());
  {
    AutoRestorer<RetainPtr<PseudoRetainable>> restorer(&ptr);
    // |obj1| is kept alive by restorer in case it need to be restored.
    EXPECT_EQ(2, obj1.retain_count());
    EXPECT_EQ(0, obj1.release_count());
    ptr.Reset(&obj2);
    EXPECT_EQ(&obj2, ptr.Get());

    // |obj1| released by |ptr| assignment.
    EXPECT_TRUE(obj1.alive());
    EXPECT_EQ(2, obj1.retain_count());
    EXPECT_EQ(1, obj1.release_count());

    // |obj2| now kept alive by |ptr|.
    EXPECT_TRUE(obj1.alive());
    EXPECT_EQ(1, obj2.retain_count());
    EXPECT_EQ(0, obj2.release_count());
  }
  EXPECT_EQ(&obj1, ptr.Get());

  // |obj1| now kept alive again by |ptr|. Moving avoided ref churn.
  EXPECT_TRUE(obj1.alive());
  EXPECT_EQ(2, obj1.retain_count());
  EXPECT_EQ(1, obj1.release_count());

  // |obj2| dead.
  EXPECT_FALSE(obj2.alive());
  EXPECT_EQ(1, obj2.retain_count());
  EXPECT_EQ(1, obj2.release_count());
}

TEST(fxcrt, AutoRestorerRetainPtrNoOp) {
  PseudoRetainable obj1;
  RetainPtr<PseudoRetainable> ptr(&obj1);
  EXPECT_EQ(1, obj1.retain_count());
  EXPECT_EQ(0, obj1.release_count());
  {
    AutoRestorer<RetainPtr<PseudoRetainable>> restorer(&ptr);
    EXPECT_EQ(2, obj1.retain_count());
    EXPECT_EQ(0, obj1.release_count());
  }
  EXPECT_EQ(&obj1, ptr.Get());

  // Self-reassignement avoided ref churn.
  EXPECT_TRUE(obj1.alive());
  EXPECT_EQ(2, obj1.retain_count());
  EXPECT_EQ(1, obj1.release_count());
}

TEST(fxcrt, AutoRestorerRetainPtrAbandon) {
  PseudoRetainable obj1;
  PseudoRetainable obj2;
  RetainPtr<PseudoRetainable> ptr(&obj1);
  EXPECT_EQ(1, obj1.retain_count());
  EXPECT_EQ(0, obj1.release_count());
  {
    AutoRestorer<RetainPtr<PseudoRetainable>> restorer(&ptr);
    // |obj1| is kept alive by restorer in case it need to be restored.
    EXPECT_EQ(2, obj1.retain_count());
    EXPECT_EQ(0, obj1.release_count());
    ptr.Reset(&obj2);
    EXPECT_EQ(&obj2, ptr.Get());

    // |obj1| released by |ptr| assignment.
    EXPECT_EQ(2, obj1.retain_count());
    EXPECT_EQ(1, obj1.release_count());

    // |obj2| now kept alive by |ptr|.
    EXPECT_EQ(1, obj2.retain_count());
    EXPECT_EQ(0, obj2.release_count());

    restorer.AbandonRestoration();
  }
  EXPECT_EQ(&obj2, ptr.Get());

  // |obj1| now dead as a result of abandonment.
  EXPECT_FALSE(obj1.alive());
  EXPECT_EQ(2, obj1.retain_count());
  EXPECT_EQ(2, obj1.release_count());

  // |obj2| kept alive by |ptr|.
  EXPECT_TRUE(obj2.alive());
  EXPECT_EQ(1, obj2.retain_count());
  EXPECT_EQ(0, obj2.release_count());
}

namespace {

struct MoveTracker {
  MoveTracker() = default;
  MoveTracker(const MoveTracker& other)
      : value(other.value),
        copy_count(other.copy_count + 1),
        move_count(other.move_count) {}
  MoveTracker(MoveTracker&& other) noexcept
      : value(other.value),
        copy_count(other.copy_count),
        move_count(other.move_count + 1) {}
  MoveTracker& operator=(const MoveTracker& other) {
    value = other.value;
    copy_count = other.copy_count + 1;
    move_count = other.move_count;
    return *this;
  }
  MoveTracker& operator=(MoveTracker&& other) noexcept {
    value = other.value;
    copy_count = other.copy_count;
    move_count = other.move_count + 1;
    return *this;
  }
  int value = 0;
  int copy_count = 0;
  int move_count = 0;
};

}  // namespace

TEST(fxcrt, AutoRestorerUniquePtr) {
  auto ptr = std::make_unique<int>(5);
  {
    AutoRestorer<std::unique_ptr<int>> restorer(&ptr, std::make_unique<int>(6));
    EXPECT_EQ(6, *ptr);
  }
  EXPECT_EQ(5, *ptr);
}

TEST(fxcrt, AutoRestorerUniquePtrAbandon) {
  auto ptr = std::make_unique<int>(5);
  {
    AutoRestorer<std::unique_ptr<int>> restorer(&ptr, std::make_unique<int>(6));
    EXPECT_EQ(6, *ptr);
    restorer.AbandonRestoration();
  }
  EXPECT_EQ(6, *ptr);
}

TEST(fxcrt, AutoRestorerMoveSemantics) {
  MoveTracker tracker;
  tracker.value = 10;
  {
    MoveTracker replacement;
    replacement.value = 20;
    AutoRestorer<MoveTracker> restorer(&tracker, std::move(replacement));
    EXPECT_EQ(20, tracker.value);
    EXPECT_EQ(0, tracker.copy_count);
    EXPECT_GT(tracker.move_count, 0);
  }
  EXPECT_EQ(10, tracker.value);
  EXPECT_EQ(0, tracker.copy_count);
}
