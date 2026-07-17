// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcrt/cfx_timer.h"

#include <stdint.h>

#include <atomic>
#include <map>

#include "core/fxcrt/check.h"

namespace {

using TimerMap = std::map<int32_t, CFX_Timer*>;

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
std::atomic<bool> g_pwl_timers_initialized = false;

TimerMap& TimerMapForCurrentThread() {
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#endif
  thread_local TimerMap timer_map;
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
  return timer_map;
}

CFX_Timer* FindTimerWithID(int32_t timer_id) {
  if (!g_pwl_timers_initialized.load(std::memory_order_acquire)) {
    return nullptr;
  }
  TimerMap& timer_map = TimerMapForCurrentThread();
  auto it = timer_map.find(timer_id);
  return it != timer_map.end() ? it->second : nullptr;
}

TimerMap* ActiveTimerMap() {
  return g_pwl_timers_initialized.load(std::memory_order_acquire)
             ? &TimerMapForCurrentThread()
             : nullptr;
}

TimerMap* TimerMapForDestruction() {
  return &TimerMapForCurrentThread();
}
#else
TimerMap* g_pwl_timer_map = nullptr;

TimerMap* ActiveTimerMap() {
  return g_pwl_timer_map;
}

TimerMap* TimerMapForDestruction() {
  return g_pwl_timer_map;
}

CFX_Timer* FindTimerWithID(int32_t timer_id) {
  TimerMap* timer_map = ActiveTimerMap();
  if (!timer_map) {
    return nullptr;
  }
  auto it = timer_map->find(timer_id);
  return it != timer_map->end() ? it->second : nullptr;
}
#endif

}  // namespace

// static
void CFX_Timer::InitializeGlobals() {
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  CHECK(!g_pwl_timers_initialized.exchange(true, std::memory_order_acq_rel));
  TimerMapForCurrentThread().clear();
#else
  CHECK(!g_pwl_timer_map);
  g_pwl_timer_map = new TimerMap();
#endif
}

// static
void CFX_Timer::DestroyGlobals() {
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  if (g_pwl_timers_initialized.exchange(false, std::memory_order_acq_rel)) {
    TimerMapForCurrentThread().clear();
  }
#else
  delete g_pwl_timer_map;
  g_pwl_timer_map = nullptr;
#endif
}

CFX_Timer::CFX_Timer(HandlerIface* pHandlerIface,
                     CallbackIface* pCallbackIface,
                     int32_t nInterval)
    : handler_iface_(pHandlerIface), callback_iface_(pCallbackIface) {
  DCHECK(callback_iface_);
  if (handler_iface_) {
    TimerMap* timer_map = ActiveTimerMap();
    CHECK(timer_map);
    const int32_t timer_id = handler_iface_->SetTimer(nInterval, TimerProc);
    if (timer_id != HandlerIface::kInvalidTimerID) {
      // The callback carries no handler context, so never replace an existing
      // registry entry if an embedder violates the active-id uniqueness rule.
      const bool inserted = timer_map->emplace(timer_id, this).second;
      if (inserted) {
        timer_id_ = timer_id;
      }
    }
    if (timer_id != HandlerIface::kInvalidTimerID && !HasValidID()) {
      handler_iface_->KillTimer(timer_id);
    }
  }
}

CFX_Timer::~CFX_Timer() {
  if (HasValidID()) {
    TimerMap* timer_map = TimerMapForDestruction();
    if (timer_map) {
      auto it = timer_map->find(timer_id_);
      if (it != timer_map->end() && it->second == this) {
        timer_map->erase(it);
      }
    }
    if (handler_iface_) {
      handler_iface_->KillTimer(timer_id_);
    }
  }
}

// static
void CFX_Timer::TimerProc(int32_t idEvent) {
  CFX_Timer* timer = FindTimerWithID(idEvent);
  if (timer) {
    timer->callback_iface_->OnTimerFired();
  }
}
