// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef FXJS_XFA_CFXJSE_RUNTIMEDATA_H_
#define FXJS_XFA_CFXJSE_RUNTIMEDATA_H_

#include <stdint.h>

#include <memory>
#include <unordered_map>

#include "core/fxcrt/observed_ptr.h"
#include "fxjs/cfxjs_engine.h"
#include "v8/include/v8-forward.h"
#include "v8/include/v8-persistent-handle.h"

class CFXJSE_HostObject;

class CFXJSE_RuntimeData final : public CFXJS_PerIsolateData::ExtensionIface,
                                 public fxcrt::Observable {
 public:
  static CFXJSE_RuntimeData* Get(v8::Isolate* pIsolate);

  CFXJSE_RuntimeData(const CFXJSE_RuntimeData&) = delete;
  CFXJSE_RuntimeData& operator=(const CFXJSE_RuntimeData&) = delete;
  ~CFXJSE_RuntimeData() override;

  v8::Local<v8::Context> GetRootContext(v8::Isolate* pIsolate);

  uintptr_t AddHostObject(CFXJSE_HostObject* host_object);
  void RemoveHostObject(uintptr_t id);
  CFXJSE_HostObject* GetHostObject(uintptr_t id) const;

 private:
  static std::unique_ptr<CFXJSE_RuntimeData> Create(v8::Isolate* pIsolate);

  CFXJSE_RuntimeData();

  v8::Global<v8::FunctionTemplate> root_context_global_template_;
  v8::Global<v8::Context> root_context_;
  uintptr_t next_host_object_id_ = 0;
  std::unordered_map<uintptr_t, CFXJSE_HostObject*> host_objects_;
};

#endif  // FXJS_XFA_CFXJSE_RUNTIMEDATA_H_
