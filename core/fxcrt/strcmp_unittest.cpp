// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcrt/strcmp.h"

#include "testing/gtest/include/gtest/gtest.h"

TEST(FxStrcmpUnittest, Basic) {
    EXPECT_EQ(fxcrt::fx_strcmp("hello", "hello"), 0);
    EXPECT_LT(fxcrt::fx_strcmp("hello", "world"), 0);
    EXPECT_GT(fxcrt::fx_strcmp("world", "hello"), 0);
    EXPECT_LT(fxcrt::fx_strcmp("hello", "helloworld"), 0);
}

TEST(FxStrcmpUnittest, NullPointers) {
    EXPECT_EQ(fxcrt::fx_strcmp(nullptr, nullptr), 0);
    EXPECT_LT(fxcrt::fx_strcmp(nullptr, "hello"), 0);
    EXPECT_GT(fxcrt::fx_strcmp("hello", nullptr), 0);
}

TEST(FxStrcmpUnittest, EmptyStrings) {
    EXPECT_GT(fxcrt::fx_strcmp("hello", ""), 0);
    EXPECT_LT(fxcrt::fx_strcmp("", "hello"), 0);
    EXPECT_EQ(fxcrt::fx_strcmp("", ""), 0);
    EXPECT_GT(fxcrt::fx_strcmp("", nullptr), 0);
}
