// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::FX_SAFE_UINT32;
use crate::jbig2_bit_stream::CJBig2_BitStream;
use crate::jbig2_define::kJBig2OOB;
use crate::jbig2_huffman_table::CJBig2_HuffmanTable;

// The C++ CJBig2_HuffmanDecoder keeps a pointer to its stream, and its users
// read from that stream directly as well while the decoder is around. Rust
// does not allow that, so DecodeAValue() takes the stream as a parameter
// instead.
pub struct CJBig2_HuffmanDecoder {}

impl CJBig2_HuffmanDecoder {
    pub fn new() -> Self {
        Self {}
    }

    pub fn DecodeAValue(
        &self,
        stream_: &mut CJBig2_BitStream,
        pTable: &CJBig2_HuffmanTable,
        nResult: &mut i32,
    ) -> i32 {
        let mut nSafeVal = FX_SAFE_UINT32::new(0);
        let max_codelen = pTable.MaxCodeLen();
        for nBits in 1..=max_codelen {
            let mut nTmp: u32 = 0;
            if stream_.read1Bit(&mut nTmp) == -1 {
                return -1;
            }

            nSafeVal *= 2u32;
            if !nSafeVal.IsValid() {
                return -1;
            }

            // `nSafeVal`'s lowest bit is clear after the shift above, so adding
            // is the C++ code's `nSafeVal |= nTmp`.
            nSafeVal += nTmp;
            let Some(i) = pTable.FindLine(nBits, nSafeVal.ValueOrDie()) else {
                continue;
            };

            if pTable.IsHTOOB() && i == pTable.Size().wrapping_sub(1) {
                return kJBig2OOB;
            }

            if stream_.readNBits(pTable.GetRANGELEN()[i as usize] as u32, &mut nTmp) == -1 {
                return -1;
            }

            let offset: u32 = if pTable.IsHTOOB() { 3 } else { 2 };
            if i == pTable.Size().wrapping_sub(offset) {
                *nResult = (pTable.GetRANGELOW()[i as usize] as u32).wrapping_sub(nTmp) as i32;
            } else {
                *nResult = (pTable.GetRANGELOW()[i as usize] as u32).wrapping_add(nTmp) as i32;
            }
            return 0;
        }
        -1
    }
}
