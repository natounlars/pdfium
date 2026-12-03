// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::FX_SAFE_INT32;
use crate::jbig2_arith_decoder::{CJBig2_ArithDecoder, JBig2ArithCtx};

fn ShiftOr(val: i32, bitwise_or_val: i32) -> i32 {
    (val << 1) | bitwise_or_val
}

struct ArithIntDecodeData {
    nNeedBits: i32,
    nValue: i32,
}

const kArithIntDecodeData: [ArithIntDecodeData; 6] = [
    ArithIntDecodeData { nNeedBits: 2, nValue: 0 },
    ArithIntDecodeData { nNeedBits: 4, nValue: 4 },
    ArithIntDecodeData { nNeedBits: 6, nValue: 20 },
    ArithIntDecodeData { nNeedBits: 8, nValue: 84 },
    ArithIntDecodeData { nNeedBits: 12, nValue: 340 },
    ArithIntDecodeData { nNeedBits: 32, nValue: 4436 },
];

fn RecursiveDecode(
    decoder: &mut CJBig2_ArithDecoder,
    context: &mut [JBig2ArithCtx],
    prev: &mut i32,
    depth: usize,
) -> usize {
    const kDepthEnd: usize = kArithIntDecodeData.len() - 1;
    if depth == kDepthEnd {
        return kDepthEnd;
    }

    let pCX = &mut context[*prev as usize];
    let D = decoder.Decode(pCX);
    *prev = ShiftOr(*prev, D);
    if D == 0 {
        return depth;
    }
    RecursiveDecode(decoder, context, prev, depth + 1)
}

pub struct CJBig2_ArithIntDecoder {
    iax_: Vec<JBig2ArithCtx>,
}

impl CJBig2_ArithIntDecoder {
    pub fn new() -> Self {
        Self { iax_: vec![JBig2ArithCtx::default(); 512] }
    }

    // Returns true on success, and false when an OOB condition occurs. Many
    // callers can tolerate OOB and do not check the return value.
    pub fn Decode(&mut self, pArithDecoder: &mut CJBig2_ArithDecoder, nResult: &mut i32) -> bool {
        // This decoding algorithm is explained in "Annex A - Arithmetic Integer
        // Decoding Procedure" on page 113 of the JBIG2 specification (ISO/IEC
        // FCD 14492).
        let mut PREV: i32 = 1;
        let S = pArithDecoder.Decode(&mut self.iax_[PREV as usize]);
        PREV = ShiftOr(PREV, S);

        let nDecodeDataIndex = RecursiveDecode(pArithDecoder, &mut self.iax_, &mut PREV, 0);

        let mut nTemp: i32 = 0;
        for _ in 0..kArithIntDecodeData[nDecodeDataIndex].nNeedBits {
            let D = pArithDecoder.Decode(&mut self.iax_[PREV as usize]);
            PREV = ShiftOr(PREV, D);
            if PREV >= 256 {
                PREV = (PREV & 511) | 256;
            }
            nTemp = ShiftOr(nTemp, D);
        }
        let mut safeValue = FX_SAFE_INT32::new(kArithIntDecodeData[nDecodeDataIndex].nValue);
        safeValue += nTemp;

        // Value does not fit in int.
        if !safeValue.IsValid() {
            *nResult = 0;
            return false;
        }

        let mut nValue = safeValue.ValueOrDie();
        if S == 1 && nValue > 0 {
            nValue = -nValue;
        }

        *nResult = nValue;
        S != 1 || nValue != 0
    }
}

pub struct CJBig2_ArithIaidDecoder {
    iaid_: Vec<JBig2ArithCtx>,

    SBSYMCODELEN: u8,
}

impl CJBig2_ArithIaidDecoder {
    pub fn new(SBSYMCODELENA: u8) -> Self {
        Self {
            iaid_: vec![JBig2ArithCtx::default(); 1usize << SBSYMCODELENA],
            SBSYMCODELEN: SBSYMCODELENA,
        }
    }

    pub fn Decode(&mut self, pArithDecoder: &mut CJBig2_ArithDecoder, nResult: &mut u32) {
        let mut PREV: i32 = 1;
        for _ in 0..self.SBSYMCODELEN {
            let pCX = &mut self.iaid_[PREV as usize];
            let D = pArithDecoder.Decode(pCX);
            PREV = ShiftOr(PREV, D);
        }
        *nResult = PREV.wrapping_sub(1i32.wrapping_shl(self.SBSYMCODELEN as u32)) as u32;
    }
}
