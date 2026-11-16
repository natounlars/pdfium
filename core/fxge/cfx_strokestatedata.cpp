// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxge/cfx_strokestatedata.h"

#include <utility>

CFX_StrokeStateData::CFX_StrokeStateData() = default;

CFX_StrokeStateData::CFX_StrokeStateData(const CFX_StrokeStateData& src) =
    default;

CFX_StrokeStateData::CFX_StrokeStateData(CFX_StrokeStateData&& src) noexcept =
    default;

CFX_StrokeStateData::~CFX_StrokeStateData() = default;

CFX_StrokeStateData& CFX_StrokeStateData::operator=(
    const CFX_StrokeStateData& that) = default;

CFX_StrokeStateData& CFX_StrokeStateData::operator=(
    CFX_StrokeStateData&& that) noexcept = default;

void CFX_StrokeStateData::set_dash_array(std::vector<float> dash_array) {
  dash_array_ = std::move(dash_array);
}

CFX_RetainableStrokeStateData::CFX_RetainableStrokeStateData() = default;

// Note: can't default the copy constructor since Retainable has a deleted
// copy constructor (as it should). Instead, we want the default Retainable
// constructor to be invoked so as to create a copy with a ref-count of 1 as
// of the time it is created, then populate the remainder of the members from
// the |src| object.
CFX_RetainableStrokeStateData::CFX_RetainableStrokeStateData(
    const CFX_RetainableStrokeStateData& src)
    : CFX_StrokeStateData(src) {}

CFX_RetainableStrokeStateData::~CFX_RetainableStrokeStateData() = default;

RetainPtr<CFX_RetainableStrokeStateData> CFX_RetainableStrokeStateData::Clone()
    const {
  return pdfium::MakeRetain<CFX_RetainableStrokeStateData>(*this);
}
