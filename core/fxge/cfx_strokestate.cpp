// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxge/cfx_strokestate.h"

#include <utility>

CFX_StrokeState::CFX_StrokeState() = default;

CFX_StrokeState::CFX_StrokeState(const CFX_StrokeState& that) = default;

CFX_StrokeState::~CFX_StrokeState() = default;

void CFX_StrokeState::Emplace() {
  ref_.Emplace();
}

void CFX_StrokeState::SetLineDash(std::vector<float> dashes, float phase) {
  CFX_StrokeStateData* pData = ref_.GetPrivateCopy();
  pData->set_dash_phase(phase);
  pData->set_dash_array(std::move(dashes));
}

void CFX_StrokeState::SetLineDashPhase(float phase) {
  CFX_StrokeStateData* pData = ref_.GetPrivateCopy();
  pData->set_dash_phase(phase);
}

std::vector<float> CFX_StrokeState::GetLineDashArray() const {
  std::vector<float> ret;
  if (ref_.GetObject()) {
    ret = ref_.GetObject()->dash_array();
  }
  return ret;
}

size_t CFX_StrokeState::GetLineDashSize() const {
  return ref_.GetObject() ? ref_.GetObject()->dash_array().size() : 0;
}

float CFX_StrokeState::GetLineDashPhase() const {
  return ref_.GetObject() ? ref_.GetObject()->dash_phase() : 1.0f;
}

float CFX_StrokeState::GetLineWidth() const {
  return ref_.GetObject() ? ref_.GetObject()->line_width() : 1.0f;
}

void CFX_StrokeState::SetLineWidth(float width) {
  ref_.GetPrivateCopy()->set_line_width(width);
}

CFX_StrokeStateData::LineCap CFX_StrokeState::GetLineCap() const {
  return ref_.GetObject() ? ref_.GetObject()->line_cap()
                          : CFX_StrokeStateData::LineCap::kButt;
}
void CFX_StrokeState::SetLineCap(CFX_StrokeStateData::LineCap cap) {
  ref_.GetPrivateCopy()->set_line_cap(cap);
}

CFX_StrokeStateData::LineJoin CFX_StrokeState::GetLineJoin() const {
  return ref_.GetObject() ? ref_.GetObject()->line_join()
                          : CFX_StrokeStateData::LineJoin::kMiter;
}

void CFX_StrokeState::SetLineJoin(CFX_StrokeStateData::LineJoin join) {
  ref_.GetPrivateCopy()->set_line_join(join);
}

float CFX_StrokeState::GetMiterLimit() const {
  return ref_.GetObject() ? ref_.GetObject()->miter_limit() : 10.f;
}

void CFX_StrokeState::SetMiterLimit(float limit) {
  ref_.GetPrivateCopy()->set_miter_limit(limit);
}
