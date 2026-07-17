// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/js_embedder_test.h"

#include <memory>

#include "testing/v8_test_environment.h"
#include "v8/include/v8-locker.h"

JSEmbedderTest::JSEmbedderTest() = default;

JSEmbedderTest::~JSEmbedderTest() = default;

void JSEmbedderTest::SetUp() {
  locker_ = std::make_unique<v8::Locker>(isolate());
  EmbedderTest::SetUp();
}

void JSEmbedderTest::TearDown() {
  EmbedderTest::TearDown();
  locker_.reset();
}

v8::Isolate* JSEmbedderTest::isolate() const {
  return V8TestEnvironment::GetInstance()->isolate();
}
