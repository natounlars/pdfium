// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXGE_CFX_GRAPHICSSTATE_H_
#define CORE_FXGE_CFX_GRAPHICSSTATE_H_

#include <stdint.h>

#include "core/fxcrt/fx_coordinates.h"
#include "core/fxge/cfx_strokestatedata.h"

struct CFX_GraphicsState {
  CFX_GraphicsState();
  CFX_GraphicsState(const CFX_GraphicsState& other);
  CFX_GraphicsState(CFX_GraphicsState&& other) noexcept;
  ~CFX_GraphicsState();

  CFX_GraphicsState& operator=(const CFX_GraphicsState& other);
  CFX_GraphicsState& operator=(CFX_GraphicsState&& other) noexcept;

  void Reset();

  CFX_Matrix ctm;
  CFX_StrokeStateData stroke_state;
  uint32_t stroke_color = 0;
  uint32_t fill_color = 0;
};

#endif  // CORE_FXGE_CFX_GRAPHICSSTATE_H_
