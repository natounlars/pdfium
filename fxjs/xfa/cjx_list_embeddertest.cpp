// Copyright 2019 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "fxjs/fxv8.h"
#include "fxjs/xfa/cfxjse_context.h"
#include "fxjs/xfa/cfxjse_engine.h"
#include "fxjs/xfa/cfxjse_isolatetracker.h"
#include "testing/embedder_test_environment.h"
#include "testing/embedder_test_timer_handling_delegate.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/v8_test_environment.h"
#include "testing/xfa_js_embedder_test.h"
#include "v8/include/v8-isolate.h"
#include "xfa/fxfa/parser/cxfa_attachnodelist.h"
#include "xfa/fxfa/parser/cxfa_document.h"

class CJXListEmbedderTest : public XFAJSEmbedderTest {};

TEST_F(CJXListEmbedderTest, ReclaimListWhenJSDrops) {
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));

  CFXJSE_Engine* engine = GetScriptContext();
  ASSERT_TRUE(engine);
  EXPECT_EQ(engine->GetListBindingCountForTesting(), 0u);

  {
    CFXJSE_ScopeUtil_IsolateHandleContext scope(engine->GetJseContextForTest());
    CXFA_Node* root = GetXFADocument()->GetRoot();
    auto* list = cppgc::MakeGarbageCollected<CXFA_AttachNodeList>(
        GetXFADocument()->GetHeap()->GetAllocationHandle(), GetXFADocument(),
        root);
    v8::Local<v8::Object> v8_list = engine->NewNormalXFAObject(list);
    EXPECT_FALSE(v8_list.IsEmpty());
    EXPECT_EQ(engine->GetListBindingCountForTesting(), 1u);
  }

  {
    v8::Isolate::Scope isolate_scope(isolate());
    isolate()->RequestGarbageCollectionForTesting(
        v8::Isolate::kFullGarbageCollection);
  }

  EXPECT_EQ(engine->GetListBindingCountForTesting(), 0u);

  ForceCppGarbageCollection();
}

TEST_F(CJXListEmbedderTest, DocumentDestructionNeutralizesList) {
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));

  CFXJSE_Engine* engine = GetScriptContext();
  ASSERT_TRUE(engine);
  EXPECT_EQ(engine->GetListBindingCountForTesting(), 0u);

  v8::Global<v8::Object> lingering_list;
  {
    CFXJSE_ScopeUtil_IsolateHandleContext scope(engine->GetJseContextForTest());
    CXFA_Node* root = GetXFADocument()->GetRoot();
    auto* list = cppgc::MakeGarbageCollected<CXFA_AttachNodeList>(
        GetXFADocument()->GetHeap()->GetAllocationHandle(), GetXFADocument(),
        root);
    v8::Local<v8::Object> v8_list = engine->NewNormalXFAObject(list);
    EXPECT_EQ(engine->GetListBindingCountForTesting(), 1u);
    lingering_list.Reset(isolate(), v8_list);
  }

  CloseDocument();

  {
    v8::Isolate::Scope isolate_scope(isolate());
    v8::HandleScope handle_scope(isolate());
    v8::Local<v8::Object> local_obj = lingering_list.Get(isolate());
    ASSERT_FALSE(local_obj.IsEmpty());
    EXPECT_FALSE(FXJSE_RetrieveObjectBinding(local_obj));
  }

  lingering_list.Reset();

  {
    v8::Isolate::Scope isolate_scope(isolate());
    isolate()->RequestGarbageCollectionForTesting(
        v8::Isolate::kFullGarbageCollection);
  }
}

// Should not crash.
TEST_F(CJXListEmbedderTest, Bug1263) {
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));

  EXPECT_FALSE(Execute("nodes.insert($form,$)"));
}

// Should not crash.
TEST_F(CJXListEmbedderTest, Bug504416752) {
  auto& delegate = SetOwnedDelegate<EmbedderTestTimerHandlingDelegate>();

  ASSERT_TRUE(OpenDocument("bug_504416752.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  DoOpenActions();

  ForceCppGarbageCollection();

  for (int i = 0; i < 1000; ++i) {
    delegate.AdvanceTime(10);
    V8TestEnvironment::PumpPlatformMessageLoop(
        V8TestEnvironment::GetInstance()->isolate());
  }
}
