// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXGE_CFX_STROKESTATE_H_
#define CORE_FXGE_CFX_STROKESTATE_H_

#include <stddef.h>

#include <vector>

#include "core/fxcrt/shared_copy_on_write.h"
#include "core/fxge/cfx_strokestatedata.h"

class CFX_StrokeState {
 public:
  CFX_StrokeState();
  CFX_StrokeState(const CFX_StrokeState& that);
  ~CFX_StrokeState();

  void Emplace();

  void SetLineDash(std::vector<float> dashes, float phase);
  void SetLineDashPhase(float phase);
  std::vector<float> GetLineDashArray() const;
  size_t GetLineDashSize() const;
  float GetLineDashPhase() const;

  float GetLineWidth() const;
  void SetLineWidth(float width);

  CFX_StrokeStateData::LineCap GetLineCap() const;
  void SetLineCap(CFX_StrokeStateData::LineCap cap);

  CFX_StrokeStateData::LineJoin GetLineJoin() const;
  void SetLineJoin(CFX_StrokeStateData::LineJoin join);

  float GetMiterLimit() const;
  void SetMiterLimit(float limit);

  // FIXME(tsepez): remove when all StrokeStateData usage gone.
  const CFX_StrokeStateData* GetObject() const { return ref_.GetObject(); }

 private:
  SharedCopyOnWrite<CFX_RetainableStrokeStateData> ref_;
};

#endif  // CORE_FXGE_CFX_STROKESTATE_H_
