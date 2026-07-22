// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxcodec/bmp/cfx_bmpcontext.h"

namespace fxcodec {

BmpBackend::BmpBackend(BmpDecoderDelegate* pDelegate) : delegate_(pDelegate) {}

BmpBackend::~BmpBackend() = default;

}  // namespace fxcodec
