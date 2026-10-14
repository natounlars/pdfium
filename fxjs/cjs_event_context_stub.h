// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef FXJS_CJS_EVENT_CONTEXT_STUB_H_
#define FXJS_CJS_EVENT_CONTEXT_STUB_H_

#include "fxjs/ijs_event_context.h"

class CJS_EventContextStub final : public IJS_EventContext {
 public:
  CJS_EventContextStub();
  ~CJS_EventContextStub() override;

  // IJS_EventContext:
  std::optional<IJS_Runtime::JS_Error> RunScript(
      const WideString& script) override;

  void OnDoc_Open(const WideString& strTargetName) override {}
  void OnDoc_WillPrint() override {}
  void OnDoc_DidPrint() override {}
  void OnDoc_WillSave() override {}
  void OnDoc_DidSave() override {}
  void OnDoc_WillClose() override {}
  void OnPage_Open() override {}
  void OnPage_Close() override {}
  void OnPage_InView() override {}
  void OnPage_OutView() override {}
  void OnField_MouseDown(CFFL_FieldAction* data,
                         CPDF_FormField* target) override {}
  void OnField_MouseEnter(CFFL_FieldAction* data,
                          CPDF_FormField* target) override {}
  void OnField_MouseExit(CFFL_FieldAction* data,
                         CPDF_FormField* target) override {}
  void OnField_MouseUp(CFFL_FieldAction* data,
                       CPDF_FormField* target) override {}
  void OnField_Focus(CFFL_FieldAction* data, CPDF_FormField* target) override {}
  void OnField_Blur(CFFL_FieldAction* data, CPDF_FormField* target) override {}
  void OnField_Calculate(CPDF_FormField* pSource,
                         CPDF_FormField* pTarget,
                         WideString* pValue,
                         bool* pRc) override {}
  void OnField_Format(CPDF_FormField* pTarget, WideString* Value) override {}
  void OnField_Keystroke(CFFL_FieldAction* data,
                         CPDF_FormField* target) override {}
  void OnField_Validate(CFFL_FieldAction* data,
                        CPDF_FormField* target) override {}
  void OnExternal_Exec() override {}
};

#endif  // FXJS_CJS_EVENT_CONTEXT_STUB_H_
