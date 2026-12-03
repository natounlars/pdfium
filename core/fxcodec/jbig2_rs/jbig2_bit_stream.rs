// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::FX_SAFE_UINT32;

fn ValidatedSpan(sp: &[u8]) -> &[u8] {
    if sp.len() > 256 * 1024 * 1024 {
        return &[];
    }
    sp
}

pub struct CJBig2_BitStream<'a> {
    span_: &'a [u8],
    byte_idx_: u32, // Must always be <= `span_.len()`.
    bit_idx_: u32,  // Must Always be in [0..7].
    key_: u64,
}

impl<'a> CJBig2_BitStream<'a> {
    pub fn new(pSrcStream: &'a [u8], key: u64) -> Self {
        Self { span_: ValidatedSpan(pSrcStream), byte_idx_: 0, bit_idx_: 0, key_: key }
    }

    // TODO(thestig): readFoo() should return bool.
    pub fn readNBits(&mut self, dwBits: u32, dwResult: &mut u32) -> i32 {
        if !self.IsInBounds() {
            return -1;
        }

        let mut dwBitPos = self.getBitPos();
        if dwBitPos > self.LengthInBits() {
            return -1;
        }

        *dwResult = 0;
        if dwBitPos.wrapping_add(dwBits) <= self.LengthInBits() {
            dwBitPos = dwBits;
        } else {
            dwBitPos = self.LengthInBits() - dwBitPos;
        }

        while dwBitPos > 0 {
            *dwResult = (*dwResult << 1)
                | ((self.span_[self.byte_idx_ as usize] >> (7 - self.bit_idx_)) & 0x01) as u32;
            self.AdvanceBit();
            dwBitPos -= 1;
        }
        0
    }

    // The C++ code overloads readNBits().
    pub fn readNBits_i32(&mut self, dwBits: u32, nResult: &mut i32) -> i32 {
        if !self.IsInBounds() {
            return -1;
        }

        let mut dwBitPos = self.getBitPos();
        if dwBitPos > self.LengthInBits() {
            return -1;
        }

        *nResult = 0;
        if dwBitPos.wrapping_add(dwBits) <= self.LengthInBits() {
            dwBitPos = dwBits;
        } else {
            dwBitPos = self.LengthInBits() - dwBitPos;
        }

        while dwBitPos > 0 {
            *nResult = (*nResult << 1)
                | ((self.span_[self.byte_idx_ as usize] >> (7 - self.bit_idx_)) & 0x01) as i32;
            self.AdvanceBit();
            dwBitPos -= 1;
        }
        0
    }

    pub fn read1Bit(&mut self, dwResult: &mut u32) -> i32 {
        if !self.IsInBounds() {
            return -1;
        }

        *dwResult = ((self.span_[self.byte_idx_ as usize] >> (7 - self.bit_idx_)) & 0x01) as u32;
        self.AdvanceBit();
        0
    }

    // The C++ code overloads read1Bit().
    pub fn read1Bit_bool(&mut self, bResult: &mut bool) -> i32 {
        if !self.IsInBounds() {
            return -1;
        }

        *bResult = ((self.span_[self.byte_idx_ as usize] >> (7 - self.bit_idx_)) & 0x01) != 0;
        self.AdvanceBit();
        0
    }

    pub fn read1Byte(&mut self, cResult: &mut u8) -> i32 {
        if !self.IsInBounds() {
            return -1;
        }

        *cResult = self.span_[self.byte_idx_ as usize];
        self.byte_idx_ += 1;
        0
    }

    pub fn readInteger(&mut self, dwResult: &mut u32) -> i32 {
        let i = self.byte_idx_ as usize;
        if i + 3 >= self.span_.len() {
            return -1;
        }

        *dwResult = ((self.span_[i] as u32) << 24)
            | ((self.span_[i + 1] as u32) << 16)
            | ((self.span_[i + 2] as u32) << 8)
            | (self.span_[i + 3] as u32);
        self.byte_idx_ += 4;
        0
    }

    pub fn readShortInteger(&mut self, dwResult: &mut u16) -> i32 {
        let i = self.byte_idx_ as usize;
        if i + 1 >= self.span_.len() {
            return -1;
        }

        *dwResult = ((self.span_[i] as u16) << 8) | (self.span_[i + 1] as u16);
        self.byte_idx_ += 2;
        0
    }

    pub fn alignByte(&mut self) {
        if self.bit_idx_ != 0 {
            self.addOffset(1);
            self.bit_idx_ = 0;
        }
    }

    pub fn getCurByte(&self) -> u8 {
        if self.IsInBounds() {
            self.span_[self.byte_idx_ as usize]
        } else {
            0
        }
    }

    pub fn incByteIdx(&mut self) {
        self.addOffset(1);
    }

    pub fn getCurByte_arith(&self) -> u8 {
        if self.IsInBounds() {
            self.span_[self.byte_idx_ as usize]
        } else {
            0xFF
        }
    }

    pub fn getNextByte_arith(&self) -> u8 {
        let i = self.byte_idx_ as usize + 1;
        if i < self.span_.len() {
            self.span_[i]
        } else {
            0xFF
        }
    }

    pub fn getOffset(&self) -> u32 {
        self.byte_idx_
    }

    pub fn setOffset(&mut self, dwOffset: u32) {
        self.byte_idx_ = std::cmp::min(dwOffset, u32::try_from(self.getBufSpan().len()).unwrap());
    }

    pub fn addOffset(&mut self, dwDelta: u32) {
        let mut new_offset = FX_SAFE_UINT32::new(self.byte_idx_);
        new_offset += dwDelta;
        if new_offset.IsValid() {
            self.setOffset(new_offset.ValueOrDie());
        }
    }

    pub fn getBitPos(&self) -> u32 {
        (self.byte_idx_ << 3).wrapping_add(self.bit_idx_)
    }

    pub fn setBitPos(&mut self, dwBitPos: u32) {
        self.byte_idx_ = dwBitPos >> 3;
        self.bit_idx_ = dwBitPos & 7;
    }

    pub fn getBufSpan(&self) -> &'a [u8] {
        self.span_
    }

    pub fn getCurrentSpan(&self, size: u32) -> &'a [u8] {
        &self.span_[self.byte_idx_ as usize..][..size as usize]
    }

    pub fn getByteLeft(&self) -> u32 {
        let mut result = FX_SAFE_UINT32::new(self.getBufSpan().len());
        result -= self.byte_idx_;
        result.ValueOrDie()
    }

    #[allow(dead_code)]
    pub fn getKey(&self) -> u64 {
        self.key_
    }

    pub fn IsInBounds(&self) -> bool {
        (self.byte_idx_ as usize) < self.getBufSpan().len()
    }

    fn AdvanceBit(&mut self) {
        if self.bit_idx_ == 7 {
            self.byte_idx_ += 1;
            self.bit_idx_ = 0;
        } else {
            self.bit_idx_ += 1;
        }
    }

    fn LengthInBits(&self) -> u32 {
        let mut result = FX_SAFE_UINT32::new(self.getBufSpan().len());
        result *= 8u32;
        result.ValueOrDie()
    }
}
