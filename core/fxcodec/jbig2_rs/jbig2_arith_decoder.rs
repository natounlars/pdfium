// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::jbig2_bit_stream::CJBig2_BitStream;

pub struct JBig2ArithQe {
    Qe: u16,
    NMPS: u8,
    NLPS: u8,
    bSwitch: bool,
}

#[derive(Clone, Copy, Default)]
pub struct JBig2ArithCtx {
    mps_: bool,
    i_: u8,
}

impl JBig2ArithCtx {
    pub fn DecodeNLPS(&mut self, qe: &JBig2ArithQe) -> i32 {
        let D = !self.mps_;
        if qe.bSwitch {
            self.mps_ = !self.mps_;
        }
        self.i_ = qe.NLPS;
        debug_assert!((self.i_ as usize) < kQeTable.len());
        D as i32
    }

    pub fn DecodeNMPS(&mut self, qe: &JBig2ArithQe) -> i32 {
        self.i_ = qe.NMPS;
        debug_assert!((self.i_ as usize) < kQeTable.len());
        self.MPS() as i32
    }

    #[inline]
    pub fn MPS(&self) -> u32 {
        if self.mps_ {
            1
        } else {
            0
        }
    }

    #[inline]
    pub fn I(&self) -> u8 {
        self.i_
    }
}

const fn Qe(Qe: u16, NMPS: u8, NLPS: u8, bSwitch: bool) -> JBig2ArithQe {
    JBig2ArithQe { Qe, NMPS, NLPS, bSwitch }
}

#[rustfmt::skip]
static kQeTable: [JBig2ArithQe; 47] = [
    Qe(0x5601, 1, 1, true),    Qe(0x3401, 2, 6, false),
    Qe(0x1801, 3, 9, false),   Qe(0x0AC1, 4, 12, false),
    Qe(0x0521, 5, 29, false),  Qe(0x0221, 38, 33, false),
    Qe(0x5601, 7, 6, true),    Qe(0x5401, 8, 14, false),
    Qe(0x4801, 9, 14, false),  Qe(0x3801, 10, 14, false),
    Qe(0x3001, 11, 17, false), Qe(0x2401, 12, 18, false),
    Qe(0x1C01, 13, 20, false), Qe(0x1601, 29, 21, false),
    Qe(0x5601, 15, 14, true),  Qe(0x5401, 16, 14, false),
    Qe(0x5101, 17, 15, false), Qe(0x4801, 18, 16, false),
    Qe(0x3801, 19, 17, false), Qe(0x3401, 20, 18, false),
    Qe(0x3001, 21, 19, false), Qe(0x2801, 22, 19, false),
    Qe(0x2401, 23, 20, false), Qe(0x2201, 24, 21, false),
    Qe(0x1C01, 25, 22, false), Qe(0x1801, 26, 23, false),
    Qe(0x1601, 27, 24, false), Qe(0x1401, 28, 25, false),
    Qe(0x1201, 29, 26, false), Qe(0x1101, 30, 27, false),
    Qe(0x0AC1, 31, 28, false), Qe(0x09C1, 32, 29, false),
    Qe(0x08A1, 33, 30, false), Qe(0x0521, 34, 31, false),
    Qe(0x0441, 35, 32, false), Qe(0x02A1, 36, 33, false),
    Qe(0x0221, 37, 34, false), Qe(0x0141, 38, 35, false),
    Qe(0x0111, 39, 36, false), Qe(0x0085, 40, 37, false),
    Qe(0x0049, 41, 38, false), Qe(0x0025, 42, 39, false),
    Qe(0x0015, 43, 40, false), Qe(0x0009, 44, 41, false),
    Qe(0x0005, 45, 42, false), Qe(0x0001, 45, 43, false),
    Qe(0x5601, 46, 46, false),
];
const kDefaultAValue: u32 = 0x8000;

pub struct CJBig2_ArithDecoder<'s, 'a> {
    complete_: bool,
    b_: u8,
    c_: u32,
    a_: u32,
    ct_: u32,
    stream_: &'s mut CJBig2_BitStream<'a>,
}

// A CJBig2_ArithDecoder without its stream.
//
// The C++ CJBig2_Context keeps a decoder that points at the context's own
// stream alive while a generic region decode is paused. A Rust struct cannot
// hold a reference to one of its own fields, so the Rust CJBig2_Context keeps
// this instead, and turns it back into a decoder when the decode continues.
pub struct CJBig2_ArithDecoderState {
    complete_: bool,
    b_: u8,
    c_: u32,
    a_: u32,
    ct_: u32,
}

impl<'s, 'a> CJBig2_ArithDecoder<'s, 'a> {
    pub fn new(pStream: &'s mut CJBig2_BitStream<'a>) -> Self {
        let mut this = Self { complete_: false, b_: 0, c_: 0, a_: 0, ct_: 0, stream_: pStream };
        this.b_ = this.stream_.getCurByte_arith();
        this.c_ = ((this.b_ ^ 0xff) as u32) << 16;
        this.BYTEIN();
        this.c_ <<= 7;
        this.ct_ -= 7;
        this.a_ = kDefaultAValue;
        this
    }

    pub fn Attach(state: CJBig2_ArithDecoderState, pStream: &'s mut CJBig2_BitStream<'a>) -> Self {
        Self {
            complete_: state.complete_,
            b_: state.b_,
            c_: state.c_,
            a_: state.a_,
            ct_: state.ct_,
            stream_: pStream,
        }
    }

    pub fn Detach(self) -> CJBig2_ArithDecoderState {
        CJBig2_ArithDecoderState {
            complete_: self.complete_,
            b_: self.b_,
            c_: self.c_,
            a_: self.a_,
            ct_: self.ct_,
        }
    }

    // Decodes one symbol. The common case, the context's more probable symbol
    // without renormalization, is inline: it only subtracts Qe from A.
    #[inline]
    pub fn Decode(&mut self, pCX: &mut JBig2ArithCtx) -> i32 {
        let a = self.a_.wrapping_sub(kQeTable[pCX.I() as usize].Qe as u32);
        if (self.c_ >> 16) < a && (a & kDefaultAValue) != 0 {
            self.a_ = a;
            return pCX.MPS() as i32;
        }
        self.DecodeSlow(pCX)
    }

    // Decodes `count` symbols with `cx` at once, if all of them would take
    // Decode()'s common path: `cx`'s more probable symbol, without
    // renormalization. That path only subtracts Qe from A and leaves C and `cx`
    // alone, and A only shrinks, so if the last of `count` such decodes still
    // has A >= 0x8000 and C's high half < A, all of them do. Returns false,
    // having decoded nothing, if they might not.
    #[inline]
    pub fn DecodeMpsRun(&mut self, cx: &JBig2ArithCtx, count: u32) -> bool {
        let a: i64 = self.a_ as i64 - count as i64 * kQeTable[cx.I() as usize].Qe as i64;
        if a < kDefaultAValue as i64 || (self.c_ >> 16) as i64 >= a {
            return false;
        }
        self.a_ = a as u32;
        true
    }

    #[inline]
    pub fn IsComplete(&self) -> bool {
        self.complete_
    }

    // Decode() for a symbol that is not on the common path.
    fn DecodeSlow(&mut self, pCX: &mut JBig2ArithCtx) -> i32 {
        let qe = &kQeTable[pCX.I() as usize];
        self.a_ = self.a_.wrapping_sub(qe.Qe as u32);
        if (self.c_ >> 16) < self.a_ {
            let D = if self.a_ < qe.Qe as u32 { pCX.DecodeNLPS(qe) } else { pCX.DecodeNMPS(qe) };
            self.ReadValueA();
            return D;
        }

        self.c_ = self.c_.wrapping_sub(self.a_ << 16);
        let D = if self.a_ < qe.Qe as u32 { pCX.DecodeNMPS(qe) } else { pCX.DecodeNLPS(qe) };
        self.a_ = qe.Qe as u32;
        self.ReadValueA();
        D
    }

    fn BYTEIN(&mut self) {
        if self.b_ == 0xff {
            let B1 = self.stream_.getNextByte_arith();
            if B1 > 0x8f {
                self.ct_ = 8;
            } else {
                self.stream_.incByteIdx();
                self.b_ = B1;
                self.c_ = self.c_.wrapping_add(0xfe00).wrapping_sub((self.b_ as u32) << 9);
                self.ct_ = 7;
            }
        } else {
            self.stream_.incByteIdx();
            self.b_ = self.stream_.getCurByte_arith();
            self.c_ = self.c_.wrapping_add(0xff00).wrapping_sub((self.b_ as u32) << 8);
            self.ct_ = 8;
        }

        if !self.stream_.IsInBounds() {
            self.complete_ = true;
        }
    }

    fn ReadValueA(&mut self) {
        // The spec's RENORMD shifts A and C one bit at a time until A >=
        // 0x8000, reading a byte in whenever CT has reached 0. The number of
        // shifts is known from A up front (A is nonzero and below 0x8000 here),
        // so shift in as few steps as the byte reads allow, in the same order.
        let mut shifts = self.a_.leading_zeros().wrapping_sub(16);
        while shifts > self.ct_ {
            self.a_ <<= self.ct_;
            self.c_ <<= self.ct_;
            shifts -= self.ct_;
            self.ct_ = 0;
            self.BYTEIN();
        }
        self.a_ <<= shifts;
        self.c_ <<= shifts;
        self.ct_ -= shifts;
    }
}
