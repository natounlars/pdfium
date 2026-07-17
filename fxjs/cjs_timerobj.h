// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef FXJS_CJS_TIMEROBJ_H_
#define FXJS_CJS_TIMEROBJ_H_

#include <cstdint>

#include "fxjs/cjs_object.h"

class GlobalTimer;

class CJS_TimerObj final : public CJS_Object {
 public:
  static uint32_t GetObjDefnID();
  static void DefineJSObjects(CFXJS_Engine* pEngine);

  CJS_TimerObj(v8::Local<v8::Object> pObject, CJS_Runtime* pRuntime);
  ~CJS_TimerObj() override;

  void SetTimer(GlobalTimer* pTimer);
  int GetTimerID() const { return timer_id_; }
  uint64_t GetTimerGeneration() const { return timer_generation_; }

 private:
  static uint32_t ObjDefnID;

  // Weak registration identity in the current thread's GlobalTimer registry.
  int timer_id_ = 0;
  uint64_t timer_generation_ = 0;
};

#endif  // FXJS_CJS_TIMEROBJ_H_
