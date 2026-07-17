// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TESTING_JS_EMBEDDER_TEST_H_
#define TESTING_JS_EMBEDDER_TEST_H_

#include <memory>

#include "testing/embedder_test.h"

namespace v8 {
class Isolate;
class Locker;
}  // namespace v8

class JSEmbedderTest : public EmbedderTest {
 public:
  JSEmbedderTest();
  ~JSEmbedderTest() override;

  void SetUp() override;
  void TearDown() override;

  v8::Isolate* isolate() const;

 private:
  std::unique_ptr<v8::Locker> locker_;
};

#endif  // TESTING_JS_EMBEDDER_TEST_H_
