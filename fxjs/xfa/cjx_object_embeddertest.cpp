// Copyright 2022 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/xfa/cjx_object.h"

#include "fxjs/xfa/cfxjse_engine.h"
#include "fxjs/xfa/cfxjse_runtimedata.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/xfa_js_embedder_test.h"
#include "v8/include/v8-isolate.h"
#include "v8/include/v8-local-handle.h"
#include "v8/include/v8-value.h"

class CJXObjectEmbedderTest : public XFAJSEmbedderTest {};

// Should not crash, but document is not valid.
TEST_F(CJXObjectEmbedderTest, Bug1327884) {
  ASSERT_FALSE(OpenDocument("bug_1327884.pdf"));
}

// Should not CHECK(), but document is uninteresting.
TEST_F(CJXObjectEmbedderTest, Bug1333298) {
  ASSERT_TRUE(OpenDocument("bug_1333298.pdf"));
}

TEST_F(CJXObjectEmbedderTest, CrossDocumentObjectAccess) {
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));

  v8::Isolate::Scope isolate_scope(isolate());
  v8::HandleScope handle_scope(isolate());

  CFXJSE_Context::ExecutionResult exec_result = GetScriptContext()->RunScript(
      CXFA_Script::Type::Javascript, L"xfa.form", GetXFADocument()->GetRoot());
  ASSERT_TRUE(exec_result.status);
  v8::Local<v8::Value> form_val =
      v8::Local<v8::Value>::New(isolate(), exec_result.value);
  ASSERT_TRUE(form_val->IsObject());

  CFXJSE_RuntimeData* runtime_data = CFXJSE_RuntimeData::Get(isolate());
  ASSERT_TRUE(runtime_data);

  // When no engine is active on the stack, ToObject returns nullptr.
  EXPECT_EQ(nullptr, CFXJSE_Engine::ToObject(isolate(), form_val));

  // When the owning engine is active, ToObject returns the object.
  {
    CFXJSE_RuntimeData::ScopedEngine scope(runtime_data, GetScriptContext());
    EXPECT_NE(nullptr, CFXJSE_Engine::ToObject(isolate(), form_val));
  }

  // When another document's engine is active, ToObject returns nullptr.
  {
    CFXJSE_RuntimeData::ScopedEngine foreign_scope(runtime_data, nullptr);
    EXPECT_EQ(nullptr, CFXJSE_Engine::ToObject(isolate(), form_val));
  }
}
