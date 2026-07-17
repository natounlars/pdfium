// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef FXJS_GLOBAL_TIMER_H_
#define FXJS_GLOBAL_TIMER_H_

#include <cstdint>

#include "core/fxcrt/cfx_timer.h"
#include "core/fxcrt/unowned_ptr.h"
#include "fxjs/cjs_runtime.h"

class CJS_App;

class GlobalTimer {
 public:
  enum class Type : bool {
    kRepeating = false,
    kOneShot = true,
  };

  static void InitializeGlobals();
  static void DestroyGlobals();

  using TimerCallbackForTesting = void (*)(GlobalTimer* timer);

  GlobalTimer(CJS_App* pObj,
              CJS_Runtime* pRuntime,
              Type nType,
              const WideString& script,
              uint32_t dwElapse,
              uint32_t dwTimeOut);

  // For testing only. Production timers dispatch through CJS_App.
  GlobalTimer(CFX_Timer::HandlerIface* timer_handler,
              TimerCallbackForTesting timer_proc,
              TimerCallbackForTesting cancel_proc,
              Type nType,
              const WideString& script,
              uint32_t dwElapse,
              uint32_t dwTimeOut);
  ~GlobalTimer();

  static void Trigger(int32_t nTimerID);
  static void Cancel(int32_t nTimerID, uint64_t generation);

  bool IsOneShot() const { return type_ == Type::kOneShot; }
  uint32_t GetTimeOut() const { return time_out_; }
  int32_t GetTimerID() const { return timer_id_; }
  uint64_t GetTimerGeneration() const { return generation_; }
  CJS_Runtime* GetRuntime() const { return runtime_.Get(); }
  WideString GetJScript() const { return jscript_; }

 private:
  GlobalTimer(CFX_Timer::HandlerIface* timer_handler,
              CFX_Timer::HandlerIface* timer_handler_for_testing,
              CJS_App* pObj,
              CJS_Runtime* pRuntime,
              TimerCallbackForTesting timer_proc,
              TimerCallbackForTesting cancel_proc,
              Type nType,
              const WideString& script,
              uint32_t dwElapse,
              uint32_t dwTimeOut);

  bool HasValidID() const;

  const Type type_;
  bool processing_ = false;
  int32_t timer_id_ = CFX_Timer::HandlerIface::kInvalidTimerID;
  uint64_t generation_ = 0;
  const uint32_t time_out_;
  const WideString jscript_;
  ObservedPtr<CJS_Runtime> runtime_;
  UnownedPtr<CFX_Timer::HandlerIface> const timer_handler_for_testing_;
  UnownedPtr<CJS_App> const embed_app_;
  const TimerCallbackForTesting timer_proc_;
  const TimerCallbackForTesting cancel_proc_;
};

#endif  // FXJS_GLOBAL_TIMER_H_
