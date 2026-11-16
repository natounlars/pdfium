// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/cfx_graphicsstate.h"

CFX_GraphicsState::CFX_GraphicsState() = default;

CFX_GraphicsState::CFX_GraphicsState(const CFX_GraphicsState& other) = default;

CFX_GraphicsState::CFX_GraphicsState(CFX_GraphicsState&& other) noexcept =
    default;

CFX_GraphicsState::~CFX_GraphicsState() = default;

CFX_GraphicsState& CFX_GraphicsState::operator=(
    const CFX_GraphicsState& other) = default;

CFX_GraphicsState& CFX_GraphicsState::operator=(
    CFX_GraphicsState&& other) noexcept = default;

void CFX_GraphicsState::Reset() {
  ctm = CFX_Matrix();
  stroke_state = CFX_StrokeStateData();
  stroke_color = 0;
  fill_color = 0;
}
