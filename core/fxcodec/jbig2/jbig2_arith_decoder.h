// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXCODEC_JBIG2_JBIG2_ARITH_DECODER_H_
#define CORE_FXCODEC_JBIG2_JBIG2_ARITH_DECODER_H_

#include <stdint.h>

#include <array>

#include "core/fxcrt/unowned_ptr.h"

class CJBig2_BitStream;

class JBig2ArithCtx {
 public:
  static constexpr bool kIsDataPartitionSafe = true;

  struct JBig2ArithQe {
    uint16_t Qe;
    uint8_t NMPS;
    uint8_t NLPS;
    bool bSwitch;
  };

  JBig2ArithCtx() = default;

  int DecodeNLPS(const JBig2ArithQe& qe);
  int DecodeNMPS(const JBig2ArithQe& qe);

  unsigned int MPS() const { return mps_ ? 1 : 0; }
  uint8_t I() const { return i_; }

 private:
  bool mps_ = false;
  uint8_t i_ = 0;
};

class CJBig2_ArithDecoder {
 public:
  explicit CJBig2_ArithDecoder(CJBig2_BitStream* pStream);
  ~CJBig2_ArithDecoder();

  // Decodes one symbol. The common case, the context's more probable symbol
  // without renormalization, is inline: it only subtracts Qe from A.
  int Decode(JBig2ArithCtx* pCX) {
    const unsigned int a = a_ - kQeTable[pCX->I()].Qe;
    if ((c_ >> 16) < a && (a & kDefaultAValue)) {
      a_ = a;
      return pCX->MPS();
    }
    return DecodeSlow(pCX);
  }

  // Decodes `count` symbols with `cx` at once, if all of them would take
  // Decode()'s common path: `cx`'s more probable symbol, without
  // renormalization. That path only subtracts Qe from A and leaves C and `cx`
  // alone, and A only shrinks, so if the last of `count` such decodes still
  // has A >= 0x8000 and C's high half < A, all of them do. Returns false,
  // having decoded nothing, if they might not.
  bool DecodeMpsRun(const JBig2ArithCtx& cx, uint32_t count) {
    const int64_t a = static_cast<int64_t>(a_) -
                      static_cast<int64_t>(count) * kQeTable[cx.I()].Qe;
    if (a < kDefaultAValue || (c_ >> 16) >= a) {
      return false;
    }
    a_ = static_cast<unsigned int>(a);
    return true;
  }

  bool IsComplete() const { return complete_; }

 private:
  static constexpr auto kQeTable =
      std::to_array<const JBig2ArithCtx::JBig2ArithQe>(
          {// Stupid hack to keep clang-format from reformatting this badly.
           {0x5601, 1, 1, true},    {0x3401, 2, 6, false},
           {0x1801, 3, 9, false},   {0x0AC1, 4, 12, false},
           {0x0521, 5, 29, false},  {0x0221, 38, 33, false},
           {0x5601, 7, 6, true},    {0x5401, 8, 14, false},
           {0x4801, 9, 14, false},  {0x3801, 10, 14, false},
           {0x3001, 11, 17, false}, {0x2401, 12, 18, false},
           {0x1C01, 13, 20, false}, {0x1601, 29, 21, false},
           {0x5601, 15, 14, true},  {0x5401, 16, 14, false},
           {0x5101, 17, 15, false}, {0x4801, 18, 16, false},
           {0x3801, 19, 17, false}, {0x3401, 20, 18, false},
           {0x3001, 21, 19, false}, {0x2801, 22, 19, false},
           {0x2401, 23, 20, false}, {0x2201, 24, 21, false},
           {0x1C01, 25, 22, false}, {0x1801, 26, 23, false},
           {0x1601, 27, 24, false}, {0x1401, 28, 25, false},
           {0x1201, 29, 26, false}, {0x1101, 30, 27, false},
           {0x0AC1, 31, 28, false}, {0x09C1, 32, 29, false},
           {0x08A1, 33, 30, false}, {0x0521, 34, 31, false},
           {0x0441, 35, 32, false}, {0x02A1, 36, 33, false},
           {0x0221, 37, 34, false}, {0x0141, 38, 35, false},
           {0x0111, 39, 36, false}, {0x0085, 40, 37, false},
           {0x0049, 41, 38, false}, {0x0025, 42, 39, false},
           {0x0015, 43, 40, false}, {0x0009, 44, 41, false},
           {0x0005, 45, 42, false}, {0x0001, 45, 43, false},
           {0x5601, 46, 46, false}});
  static constexpr unsigned int kDefaultAValue = 0x8000;

  // Decode() for a symbol that is not on the common path.
  int DecodeSlow(JBig2ArithCtx* pCX);
  void BYTEIN();
  void ReadValueA();

  bool complete_ = false;
  uint8_t b_;
  unsigned int c_;
  unsigned int a_;
  unsigned int ct_;
  UnownedPtr<CJBig2_BitStream> const stream_;
};

#endif  // CORE_FXCODEC_JBIG2_JBIG2_ARITH_DECODER_H_
