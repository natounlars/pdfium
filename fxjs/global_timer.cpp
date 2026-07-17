// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "fxjs/global_timer.h"

#include <atomic>
#include <limits>
#include <map>

#include "core/fxcrt/cfx_timer.h"
#include "core/fxcrt/check.h"
#include "fxjs/cjs_app.h"

namespace {

using TimerMap = std::map<int32_t, GlobalTimer*>;

struct TimerRegistry {
  TimerMap timers;
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  uint64_t next_generation = 0;
#endif
};

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
std::atomic<bool> g_global_timers_initialized = false;

TimerRegistry& RegistryForCurrentThread() {
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#endif
  thread_local TimerRegistry registry;
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
  return registry;
}

TimerRegistry* ActiveTimerRegistry() {
  return g_global_timers_initialized.load(std::memory_order_acquire)
             ? &RegistryForCurrentThread()
             : nullptr;
}

TimerRegistry* TimerRegistryForDestruction() {
  return &RegistryForCurrentThread();
}
#else
TimerRegistry* g_global_timer_registry = nullptr;
uint64_t g_next_timer_generation = 0;

TimerRegistry* ActiveTimerRegistry() {
  return g_global_timer_registry;
}

TimerRegistry* TimerRegistryForDestruction() {
  return g_global_timer_registry;
}
#endif

GlobalTimer* FindTimerWithID(TimerRegistry* registry, int32_t timer_id) {
  if (!registry) {
    return nullptr;
  }
  TimerMap& timers = registry->timers;
  auto it = timers.find(timer_id);
  return it != timers.end() ? it->second : nullptr;
}

GlobalTimer* FindTimer(TimerRegistry* registry,
                       int32_t timer_id,
                       uint64_t generation) {
  GlobalTimer* timer = FindTimerWithID(registry, timer_id);
  return timer && timer->GetTimerGeneration() == generation ? timer : nullptr;
}

uint64_t NextTimerGeneration([[maybe_unused]] TimerRegistry* registry) {
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  CHECK(registry->next_generation != std::numeric_limits<uint64_t>::max());
  return ++registry->next_generation;
#else
  CHECK(g_next_timer_generation != std::numeric_limits<uint64_t>::max());
  return ++g_next_timer_generation;
#endif
}

}  // namespace

// static
void GlobalTimer::InitializeGlobals() {
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  CHECK(!g_global_timers_initialized.exchange(true, std::memory_order_acq_rel));
  RegistryForCurrentThread().timers.clear();
#else
  CHECK(!g_global_timer_registry);
  g_global_timer_registry = new TimerRegistry();
#endif
}

// static
void GlobalTimer::DestroyGlobals() {
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  if (g_global_timers_initialized.exchange(false, std::memory_order_acq_rel)) {
    RegistryForCurrentThread().timers.clear();
  }
#else
  delete g_global_timer_registry;
  g_global_timer_registry = nullptr;
#endif
}

GlobalTimer::GlobalTimer(CJS_App* pObj,
                         CJS_Runtime* pRuntime,
                         Type nType,
                         const WideString& script,
                         uint32_t dwElapse,
                         uint32_t dwTimeOut)
    : GlobalTimer(pRuntime->GetTimerHandler(),
                  nullptr,
                  pObj,
                  pRuntime,
                  nullptr,
                  nullptr,
                  nType,
                  script,
                  dwElapse,
                  dwTimeOut) {}

GlobalTimer::GlobalTimer(CFX_Timer::HandlerIface* timer_handler,
                         TimerCallbackForTesting timer_proc,
                         TimerCallbackForTesting cancel_proc,
                         Type nType,
                         const WideString& script,
                         uint32_t dwElapse,
                         uint32_t dwTimeOut)
    : GlobalTimer(timer_handler,
                  timer_handler,
                  nullptr,
                  nullptr,
                  timer_proc,
                  cancel_proc,
                  nType,
                  script,
                  dwElapse,
                  dwTimeOut) {}

GlobalTimer::GlobalTimer(CFX_Timer::HandlerIface* timer_handler,
                         CFX_Timer::HandlerIface* timer_handler_for_testing,
                         CJS_App* pObj,
                         CJS_Runtime* pRuntime,
                         TimerCallbackForTesting timer_proc,
                         TimerCallbackForTesting cancel_proc,
                         Type nType,
                         const WideString& script,
                         uint32_t dwElapse,
                         uint32_t dwTimeOut)
    : type_(nType),
      time_out_(dwTimeOut),
      jscript_(script),
      runtime_(pRuntime),
      timer_handler_for_testing_(timer_handler_for_testing),
      embed_app_(pObj),
      timer_proc_(timer_proc),
      cancel_proc_(cancel_proc) {
  CHECK(timer_handler);
  TimerRegistry* registry = ActiveTimerRegistry();
  CHECK(registry);
  const int32_t timer_id = timer_handler->SetTimer(dwElapse, Trigger);
  if (timer_id != CFX_Timer::HandlerIface::kInvalidTimerID) {
    // The callback carries no handler context, so never replace an existing
    // registry entry if an embedder violates the active-id uniqueness rule.
    const bool inserted = registry->timers.emplace(timer_id, this).second;
    if (inserted) {
      timer_id_ = timer_id;
      generation_ = NextTimerGeneration(registry);
    }
  }
  if (timer_id != CFX_Timer::HandlerIface::kInvalidTimerID && !HasValidID()) {
    timer_handler->KillTimer(timer_id);
  }
}

GlobalTimer::~GlobalTimer() {
  if (!HasValidID()) {
    return;
  }

  TimerRegistry* registry = TimerRegistryForDestruction();
  if (registry) {
    TimerMap& timers = registry->timers;
    auto it = timers.find(timer_id_);
    if (it != timers.end() && it->second == this &&
        it->second->GetTimerGeneration() == generation_) {
      timers.erase(it);
    }
  }

  if (runtime_ && runtime_->GetTimerHandler()) {
    runtime_->GetTimerHandler()->KillTimer(timer_id_);
  } else if (timer_handler_for_testing_) {
    timer_handler_for_testing_->KillTimer(timer_id_);
  }
}

// static
void GlobalTimer::Trigger(int32_t nTimerID) {
  TimerRegistry* registry = ActiveTimerRegistry();
  GlobalTimer* processing_timer = FindTimerWithID(registry, nTimerID);
  if (!processing_timer || processing_timer->processing_) {
    return;
  }
  processing_timer->processing_ = true;
  const uint64_t processing_generation = processing_timer->GetTimerGeneration();

  if (processing_timer->embed_app_) {
    processing_timer->embed_app_->TimerProc(processing_timer);
  } else if (processing_timer->timer_proc_) {
    processing_timer->timer_proc_(processing_timer);
  }

  // Timer proc may have destroyed timer, find the same registration again.
  registry = ActiveTimerRegistry();
  GlobalTimer* current_timer =
      FindTimer(registry, nTimerID, processing_generation);
  if (current_timer != processing_timer) {
    return;
  }
  current_timer->processing_ = false;

  if (!current_timer->IsOneShot()) {
    return;
  }
  if (current_timer->embed_app_) {
    current_timer->embed_app_->CancelProc(current_timer);
  } else if (current_timer->cancel_proc_) {
    current_timer->cancel_proc_(current_timer);
  }
}

// static
void GlobalTimer::Cancel(int32_t nTimerID, uint64_t generation) {
  GlobalTimer* pTimer = FindTimer(ActiveTimerRegistry(), nTimerID, generation);
  if (!pTimer) {
    return;
  }
  if (pTimer->embed_app_) {
    pTimer->embed_app_->CancelProc(pTimer);
  } else if (pTimer->cancel_proc_) {
    pTimer->cancel_proc_(pTimer);
  }
}

bool GlobalTimer::HasValidID() const {
  return timer_id_ != CFX_Timer::HandlerIface::kInvalidTimerID;
}
