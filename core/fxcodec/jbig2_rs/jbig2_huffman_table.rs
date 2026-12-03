// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::{FX_SAFE_INT32, FX_SAFE_UINT32};
use crate::jbig2_bit_stream::CJBig2_BitStream;

#[derive(Clone, Copy, Default)]
pub struct JBig2HuffmanCode {
    pub codelen: u32,
    pub code: u32,
}

#[derive(Clone, Copy, Default)]
pub struct JBig2TableLine {
    pub PREFLEN: u8,
    pub RANGELEN: u8,
    pub RANGELOW: i32,
}

pub struct HuffmanTable<'a> {
    pub HTOOB: bool,

    // If HTOOB is set: The last line is for the OOB symbol.
    // Its RANGELEN and RANGELOW are ignored.
    // The last two lines (before the OOB symbol line, if present)
    // are for the -infinity...value range and the value...infinity range.
    // If this table has no -infinity...value range, set its PREFLEN to 0.
    pub lines: &'a [JBig2TableLine],
}

const fn L(PREFLEN: u8, RANGELEN: u8, RANGELOW: i32) -> JBig2TableLine {
    JBig2TableLine { PREFLEN, RANGELEN, RANGELOW }
}

#[rustfmt::skip]
const kTableLine1: &[JBig2TableLine] = &[L(1, 4, 0),
                                         L(2, 8, 16),
                                         L(3, 16, 272),
                                         L(0, 32, -1),
                                         L(3, 32, 65808)];

#[rustfmt::skip]
const kTableLine2: &[JBig2TableLine] = &[L(1, 0, 0),   L(2, 0, 1),  L(3, 0, 2),
                                         L(4, 3, 3),   L(5, 6, 11), L(0, 32, -1),
                                         L(6, 32, 75), L(6, 0, 0)];

#[rustfmt::skip]
const kTableLine3: &[JBig2TableLine] = &[
    L(8, 8, -256), L(1, 0, 0),     L(2, 0, 1),   L(3, 0, 2), L(4, 3, 3),
    L(5, 6, 11),   L(8, 32, -257), L(7, 32, 75), L(6, 0, 0)];

#[rustfmt::skip]
const kTableLine4: &[JBig2TableLine] = &[L(1, 0, 1),  L(2, 0, 2),  L(3, 0, 3),
                                         L(4, 3, 4),  L(5, 6, 12), L(0, 32, -1),
                                         L(5, 32, 76)];

#[rustfmt::skip]
const kTableLine5: &[JBig2TableLine] = &[L(7, 8, -255),  L(1, 0, 1),  L(2, 0, 2),
                                         L(3, 0, 3),     L(4, 3, 4),  L(5, 6, 12),
                                         L(7, 32, -256), L(6, 32, 76)];

#[rustfmt::skip]
const kTableLine6: &[JBig2TableLine] = &[
    L(5, 10, -2048), L(4, 9, -1024), L(4, 8, -512),   L(4, 7, -256), L(5, 6, -128),
    L(5, 5, -64),    L(4, 5, -32),   L(2, 7, 0),      L(3, 7, 128),  L(3, 8, 256),
    L(4, 9, 512),    L(4, 10, 1024), L(6, 32, -2049), L(6, 32, 2048)];

#[rustfmt::skip]
const kTableLine7: &[JBig2TableLine] = &[
    L(4, 9, -1024), L(3, 8, -512), L(4, 7, -256),  L(5, 6, -128),   L(5, 5, -64),
    L(4, 5, -32),   L(4, 5, 0),    L(5, 5, 32),    L(5, 6, 64),     L(4, 7, 128),
    L(3, 8, 256),   L(3, 9, 512),  L(3, 10, 1024), L(5, 32, -1025), L(5, 32, 2048)];

#[rustfmt::skip]
const kTableLine8: &[JBig2TableLine] = &[
    L(8, 3, -15), L(9, 1, -7),  L(8, 1, -5),   L(9, 0, -3),   L(7, 0, -2),
    L(4, 0, -1),  L(2, 1, 0),   L(5, 0, 2),    L(6, 0, 3),    L(3, 4, 4),
    L(6, 1, 20),  L(4, 4, 22),  L(4, 5, 38),   L(5, 6, 70),   L(5, 7, 134),
    L(6, 7, 262), L(7, 8, 390), L(6, 10, 646), L(9, 32, -16), L(9, 32, 1670),
    L(2, 0, 0)];

#[rustfmt::skip]
const kTableLine9: &[JBig2TableLine] = &[
    L(8, 4, -31),   L(9, 2, -15), L(8, 2, -11), L(9, 1, -7),    L(7, 1, -5),
    L(4, 1, -3),    L(3, 1, -1),  L(3, 1, 1),   L(5, 1, 3),     L(6, 1, 5),
    L(3, 5, 7),     L(6, 2, 39),  L(4, 5, 43),  L(4, 6, 75),    L(5, 7, 139),
    L(5, 8, 267),   L(6, 8, 523), L(7, 9, 779), L(6, 11, 1291), L(9, 32, -32),
    L(9, 32, 3339), L(2, 0, 0)];

#[rustfmt::skip]
const kTableLine10: &[JBig2TableLine] = &[
    L(7, 4, -21), L(8, 0, -5),    L(7, 0, -4),    L(5, 0, -3),   L(2, 2, -2),
    L(5, 0, 2),   L(6, 0, 3),     L(7, 0, 4),     L(8, 0, 5),    L(2, 6, 6),
    L(5, 5, 70),  L(6, 5, 102),   L(6, 6, 134),   L(6, 7, 198),  L(6, 8, 326),
    L(6, 9, 582), L(6, 10, 1094), L(7, 11, 2118), L(8, 32, -22), L(8, 32, 4166),
    L(2, 0, 0)];

#[rustfmt::skip]
const kTableLine11: &[JBig2TableLine] = &[
    L(1, 0, 1),  L(2, 1, 2),  L(4, 0, 4),  L(4, 1, 5),   L(5, 1, 7),
    L(5, 2, 9),  L(6, 2, 13), L(7, 2, 17), L(7, 3, 21),  L(7, 4, 29),
    L(7, 5, 45), L(7, 6, 77), L(0, 32, 0), L(7, 32, 141)];

#[rustfmt::skip]
const kTableLine12: &[JBig2TableLine] = &[
    L(1, 0, 1),  L(2, 0, 2),  L(3, 1, 3),  L(5, 0, 5),  L(5, 1, 6),
    L(6, 1, 8),  L(7, 0, 10), L(7, 1, 11), L(7, 2, 13), L(7, 3, 17),
    L(7, 4, 25), L(8, 5, 41), L(0, 32, 0), L(8, 32, 73)];

#[rustfmt::skip]
const kTableLine13: &[JBig2TableLine] = &[
    L(1, 0, 1),  L(3, 0, 2),  L(4, 0, 3),  L(5, 0, 4),   L(4, 1, 5),
    L(3, 3, 7),  L(6, 1, 15), L(6, 2, 17), L(6, 3, 21),  L(6, 4, 29),
    L(6, 5, 45), L(7, 6, 77), L(0, 32, 0), L(7, 32, 141)];

#[rustfmt::skip]
const kTableLine14: &[JBig2TableLine] = &[L(3, 0, -2), L(3, 0, -1), L(1, 0, 0),
                                          L(3, 0, 1),  L(3, 0, 2),  L(0, 32, -3),
                                          L(0, 32, 3)];

#[rustfmt::skip]
const kTableLine15: &[JBig2TableLine] = &[
    L(7, 4, -24), L(6, 2, -8),   L(5, 1, -4), L(4, 0, -2), L(3, 0, -1),
    L(1, 0, 0),   L(3, 0, 1),    L(4, 0, 2),  L(5, 1, 3),  L(6, 2, 5),
    L(7, 4, 9),   L(7, 32, -25), L(7, 32, 25)];

const kHuffmanTables: [HuffmanTable<'static>; 16] = [
    HuffmanTable { HTOOB: false, lines: &[] }, // Zero dummy to preserve indexing.
    HuffmanTable { HTOOB: false, lines: kTableLine1 },
    HuffmanTable { HTOOB: true, lines: kTableLine2 },
    HuffmanTable { HTOOB: true, lines: kTableLine3 },
    HuffmanTable { HTOOB: false, lines: kTableLine4 },
    HuffmanTable { HTOOB: false, lines: kTableLine5 },
    HuffmanTable { HTOOB: false, lines: kTableLine6 },
    HuffmanTable { HTOOB: false, lines: kTableLine7 },
    HuffmanTable { HTOOB: true, lines: kTableLine8 },
    HuffmanTable { HTOOB: true, lines: kTableLine9 },
    HuffmanTable { HTOOB: true, lines: kTableLine10 },
    HuffmanTable { HTOOB: false, lines: kTableLine11 },
    HuffmanTable { HTOOB: false, lines: kTableLine12 },
    HuffmanTable { HTOOB: false, lines: kTableLine13 },
    HuffmanTable { HTOOB: false, lines: kTableLine14 },
    HuffmanTable { HTOOB: false, lines: kTableLine15 },
];

const _: () = assert!(
    CJBig2_HuffmanTable::kNumHuffmanTables == kHuffmanTables.len(),
    "kNumHuffmanTables must be equal to the size of kHuffmanTables"
);

#[derive(Default)]
pub struct CJBig2_HuffmanTable {
    ok_: bool,
    HTOOB: bool,
    NTEMP: u32,
    CODES: Vec<JBig2HuffmanCode>,
    RANGELEN: Vec<i32>,
    RANGELOW: Vec<i32>,

    // Index for FindLine(). The first three are indexed by code length and have
    // `max_codelen_` + 1 entries.
    max_codelen_: u32,
    first_codes_: Vec<u32>,
    code_counts_: Vec<u32>,
    first_line_indices_: Vec<u32>,
    // Line indices ordered by code length, then by line index. Lines without a
    // code, i.e. with a code length of zero, are not in here.
    lines_by_length_: Vec<u32>,
}

impl CJBig2_HuffmanTable {
    pub const kNumHuffmanTables: usize = 16;

    // The C++ code overloads the constructor. This is
    // CJBig2_HuffmanTable(size_t idx).
    pub fn new_from_index(idx: usize) -> Self {
        let mut this = Self::default();
        this.ok_ = this.ParseFromTable(&kHuffmanTables[idx]);
        debug_assert!(this.ok_);
        this
    }

    // CJBig2_HuffmanTable(CJBig2_BitStream* pStream).
    pub fn new_from_stream(pStream: &mut CJBig2_BitStream) -> Self {
        let mut this = Self::default();
        this.ok_ = this.ParseFromCodedBuffer(pStream);
        this
    }

    // CJBig2_HuffmanTable(pdfium::span<uint8_t> prefix_lengths).
    // Creates a huffman table that maps a canonical code with length
    // prefix_lengths[i] to i.
    pub fn new_from_prefix_lengths(prefix_lengths: &[u8]) -> Self {
        let mut lines = vec![JBig2TableLine::default(); prefix_lengths.len() + 2];
        for (i, &length) in prefix_lengths.iter().enumerate() {
            lines[i].PREFLEN = length;
            lines[i].RANGELEN = 0;
            lines[i].RANGELOW = i as i32;
        }
        // Dummy open-ended intervals:
        lines[prefix_lengths.len()] = L(0, 0, 0);
        lines[prefix_lengths.len() + 1] = L(0, 0, 0);

        let mut this = Self::default();
        this.ok_ = this.ParseFromTable(&HuffmanTable { HTOOB: false, lines: &lines });
        this
    }

    pub fn IsHTOOB(&self) -> bool {
        self.HTOOB
    }
    pub fn Size(&self) -> u32 {
        self.NTEMP
    }
    #[allow(dead_code)]
    pub fn GetCODES(&self) -> &Vec<JBig2HuffmanCode> {
        &self.CODES
    }
    pub fn GetRANGELEN(&self) -> &Vec<i32> {
        &self.RANGELEN
    }
    pub fn GetRANGELOW(&self) -> &Vec<i32> {
        &self.RANGELOW
    }
    pub fn IsOK(&self) -> bool {
        self.ok_
    }

    pub fn MaxCodeLen(&self) -> u32 {
        self.max_codelen_
    }

    // Returns the index of the line whose code has `codelen` bits and the value
    // `code`, if there is one.
    pub fn FindLine(&self, codelen: u32, code: u32) -> Option<u32> {
        if codelen > self.max_codelen_ || code < self.first_codes_[codelen as usize] {
            return None;
        }
        let rank = code - self.first_codes_[codelen as usize];
        if rank >= self.code_counts_[codelen as usize] {
            return None;
        }
        Some(self.lines_by_length_[(self.first_line_indices_[codelen as usize] + rank) as usize])
    }

    fn ParseFromTable(&mut self, table: &HuffmanTable) -> bool {
        self.HTOOB = table.HTOOB;
        self.NTEMP = table.lines.len() as u32;
        let lines = table.lines;
        self.CODES.resize(lines.len(), JBig2HuffmanCode::default());
        self.RANGELEN.resize(lines.len(), 0);
        self.RANGELOW.resize(lines.len(), 0);
        for (i, line) in lines.iter().enumerate() {
            self.CODES[i].codelen = line.PREFLEN as u32;
            self.RANGELEN[i] = line.RANGELEN as i32;
            self.RANGELOW[i] = line.RANGELOW;
        }
        self.AssignCodesAndBuildIndex()
    }

    fn ParseFromCodedBuffer(&mut self, pStream: &mut CJBig2_BitStream) -> bool {
        let mut cTemp: u8 = 0;
        if pStream.read1Byte(&mut cTemp) == -1 {
            return false;
        }

        self.HTOOB = (cTemp & 0x01) != 0;
        let HTPS: u8 = ((cTemp >> 1) & 0x07) + 1;
        let HTRS: u8 = ((cTemp >> 4) & 0x07) + 1;
        let mut HTLOW: u32 = 0;
        let mut HTHIGH: u32 = 0;
        if pStream.readInteger(&mut HTLOW) == -1 || pStream.readInteger(&mut HTHIGH) == -1 {
            return false;
        }

        let low = HTLOW as i32;
        let high = HTHIGH as i32;
        if low > high {
            return false;
        }

        self.ExtendBuffers(false);
        let mut cur_low = FX_SAFE_INT32::new(low);
        loop {
            let NTEMP = self.NTEMP as usize;
            if (pStream.readNBits(HTPS as u32, &mut self.CODES[NTEMP].codelen) == -1)
                || (pStream.readNBits_i32(HTRS as u32, &mut self.RANGELEN[NTEMP]) == -1)
                || (self.RANGELEN[NTEMP] as usize >= 8 * std::mem::size_of_val(&cur_low))
            {
                return false;
            }
            self.RANGELOW[NTEMP] = cur_low.ValueOrDie();

            if self.RANGELEN[NTEMP] >= 32 {
                return false;
            }

            cur_low += 1i32.wrapping_shl(self.RANGELEN[NTEMP] as u32);
            if !cur_low.IsValid() {
                return false;
            }
            self.ExtendBuffers(true);
            if !(cur_low.ValueOrDie() < high) {
                break;
            }
        }

        let NTEMP = self.NTEMP as usize;
        if pStream.readNBits(HTPS as u32, &mut self.CODES[NTEMP].codelen) == -1 {
            return false;
        }

        self.RANGELEN[NTEMP] = 32;
        if low == i32::MIN {
            return false;
        }

        self.RANGELOW[NTEMP] = low - 1;
        self.ExtendBuffers(true);

        let NTEMP = self.NTEMP as usize;
        if pStream.readNBits(HTPS as u32, &mut self.CODES[NTEMP].codelen) == -1 {
            return false;
        }

        self.RANGELEN[NTEMP] = 32;
        self.RANGELOW[NTEMP] = high;
        self.ExtendBuffers(true);

        if self.HTOOB {
            let NTEMP = self.NTEMP as usize;
            if pStream.readNBits(HTPS as u32, &mut self.CODES[NTEMP].codelen) == -1 {
                return false;
            }

            self.NTEMP += 1;
        }

        self.AssignCodesAndBuildIndex()
    }

    fn AssignCodesAndBuildIndex(&mut self) -> bool {
        self.max_codelen_ = 0;
        for code in &self.CODES {
            self.max_codelen_ = std::cmp::max(code.codelen, self.max_codelen_);
        }
        let table_size = self.max_codelen_ as usize + 1;
        self.code_counts_.clear();
        self.code_counts_.resize(table_size, 0);
        for code in &self.CODES {
            self.code_counts_[code.codelen as usize] += 1;
        }
        self.code_counts_[0] = 0;

        self.first_codes_.clear();
        self.first_codes_.resize(table_size, 0);
        self.first_line_indices_.clear();
        self.first_line_indices_.resize(table_size, 0);
        let mut first_code = FX_SAFE_UINT32::new(0);
        let mut next_line_index: u32 = 0;

        for codelen in 1..=self.max_codelen_ as usize {
            first_code += self.code_counts_[codelen - 1];
            first_code *= 2u32;
            if !first_code.IsValid() {
                return false;
            }
            self.first_codes_[codelen] = first_code.ValueOrDie();
            self.first_line_indices_[codelen] = next_line_index;
            next_line_index += self.code_counts_[codelen];
        }

        // One pass over the lines assigns the codes and fills the index, with
        // `filled` as the per length cursor.
        self.lines_by_length_.resize(next_line_index as usize, 0);
        let mut filled = vec![0u32; table_size];
        for i in 0..self.CODES.len() {
            let codelen = self.CODES[i].codelen as usize;
            if codelen == 0 {
                continue;
            }
            self.CODES[i].code = self.first_codes_[codelen].wrapping_add(filled[codelen]);
            self.lines_by_length_[(self.first_line_indices_[codelen] + filled[codelen]) as usize] =
                i as u32;
            filled[codelen] += 1;
        }
        true
    }

    fn ExtendBuffers(&mut self, increment: bool) {
        if increment {
            self.NTEMP += 1;
        }

        let mut size = self.CODES.len();
        if (self.NTEMP as usize) < size {
            return;
        }

        size += 16;
        debug_assert!((self.NTEMP as usize) < size);
        self.CODES.resize(size, JBig2HuffmanCode::default());
        self.RANGELEN.resize(size, 0);
        self.RANGELOW.resize(size, 0);
    }
}
