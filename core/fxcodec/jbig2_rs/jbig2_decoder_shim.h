// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCODEC_JBIG2_RS_JBIG2_DECODER_SHIM_H_
#define CORE_FXCODEC_JBIG2_RS_JBIG2_DECODER_SHIM_H_

#include <stdint.h>

#include "third_party/rust/cxx/v1/cxx.h"

class PauseIndicatorIface;

// The C++ code that the Rust JBIG2 decoder in this directory calls. The C++
// code that calls that decoder is in core/fxcodec/jbig2/jbig2_decoder.cpp.
namespace fxcodec::jbig2_rs {

// A PauseIndicatorIface*, which can be null, in a form that cxx can hand to
// Rust code. Only lives on the stack, for the duration of a call into Rust.
class PauseIndicator {
 public:
  explicit PauseIndicator(PauseIndicatorIface* pause);
  ~PauseIndicator();

  PauseIndicator(const PauseIndicator&) = delete;
  PauseIndicator& operator=(const PauseIndicator&) = delete;

  bool IsNull() const;
  bool NeedToPauseNow() const;

 private:
  PauseIndicatorIface* const pause_;
};

// Calls FaxModule::FaxG4Decode().
uint32_t FaxG4Decode(rust::Slice<const uint8_t> src_buf,
                     uint32_t starting_bitpos,
                     int32_t width,
                     int32_t height,
                     int32_t pitch,
                     rust::Slice<uint8_t> dest_buf);

}  // namespace fxcodec::jbig2_rs

#endif  // CORE_FXCODEC_JBIG2_RS_JBIG2_DECODER_SHIM_H_
