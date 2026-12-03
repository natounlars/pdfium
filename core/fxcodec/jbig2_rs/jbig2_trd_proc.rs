// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::{CeilLog2, FX_SAFE_INT32, FX_SAFE_UINT32};
use crate::jbig2_arith_decoder::{CJBig2_ArithDecoder, JBig2ArithCtx};
use crate::jbig2_arith_int_decoder::{CJBig2_ArithIaidDecoder, CJBig2_ArithIntDecoder};
use crate::jbig2_bit_stream::CJBig2_BitStream;
use crate::jbig2_define::kJBig2OOB;
use crate::jbig2_grrd_proc::CJBig2_GRRDProc;
use crate::jbig2_huffman_decoder::CJBig2_HuffmanDecoder;
use crate::jbig2_huffman_table::CJBig2_HuffmanTable;
use crate::jbig2_image::{CJBig2_Image, JBig2ComposeOp};

fn CheckTRDDimension(dimension: u32, delta: i32) -> Option<u32> {
    let mut result = FX_SAFE_UINT32::new(dimension);
    result += delta;
    if !result.IsValid() {
        return None;
    }
    Some(result.ValueOrDie())
}

fn CheckTRDReferenceDimension(dimension: i32, shift: u32, offset: i32) -> Option<i32> {
    let mut result = FX_SAFE_INT32::new(offset);
    result += dimension >> shift;
    if !result.IsValid() {
        return None;
    }
    Some(result.ValueOrDie())
}

pub struct JBig2IntDecoderState {
    pub IADT: CJBig2_ArithIntDecoder,
    pub IAFS: CJBig2_ArithIntDecoder,
    pub IADS: CJBig2_ArithIntDecoder,
    pub IAIT: CJBig2_ArithIntDecoder,
    pub IARI: CJBig2_ArithIntDecoder,
    pub IARDW: CJBig2_ArithIntDecoder,
    pub IARDH: CJBig2_ArithIntDecoder,
    pub IARDX: CJBig2_ArithIntDecoder,
    pub IARDY: CJBig2_ArithIntDecoder,
    pub IAID: CJBig2_ArithIaidDecoder,
}

impl JBig2IntDecoderState {
    pub fn new(SBSYMCODELEN: u8) -> Self {
        Self {
            IADT: CJBig2_ArithIntDecoder::new(),
            IAFS: CJBig2_ArithIntDecoder::new(),
            IADS: CJBig2_ArithIntDecoder::new(),
            IAIT: CJBig2_ArithIntDecoder::new(),
            IARI: CJBig2_ArithIntDecoder::new(),
            IARDW: CJBig2_ArithIntDecoder::new(),
            IARDH: CJBig2_ArithIntDecoder::new(),
            IARDX: CJBig2_ArithIntDecoder::new(),
            IARDY: CJBig2_ArithIntDecoder::new(),
            IAID: CJBig2_ArithIaidDecoder::new(SBSYMCODELEN),
        }
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub enum JBig2Corner {
    JBIG2_CORNER_BOTTOMLEFT = 0,
    JBIG2_CORNER_TOPLEFT = 1,
    JBIG2_CORNER_BOTTOMRIGHT = 2,
    JBIG2_CORNER_TOPRIGHT = 3,
}

impl JBig2Corner {
    // static_cast<JBig2Corner>(value) for a value in [0, 3].
    pub fn from_u8(value: u8) -> Self {
        match value {
            0 => JBig2Corner::JBIG2_CORNER_BOTTOMLEFT,
            1 => JBig2Corner::JBIG2_CORNER_TOPLEFT,
            2 => JBig2Corner::JBIG2_CORNER_BOTTOMRIGHT,
            3 => JBig2Corner::JBIG2_CORNER_TOPRIGHT,
            _ => unreachable!(),
        }
    }
}

use JBig2Corner::*;

pub struct CJBig2_TRDProc<'t> {
    pub SBHUFF: bool,
    pub SBREFINE: bool,
    pub SBRTEMPLATE: bool,
    pub TRANSPOSED: bool,
    pub SBDEFPIXEL: bool,
    pub SBDSOFFSET: i8,
    pub SBW: u32,
    pub SBH: u32,
    pub SBNUMINSTANCES: u32,
    pub SBSTRIPS: u32,
    pub SBNUMSYMS: u32,
    pub SBSYMCODES: CJBig2_HuffmanTable,
    pub SBSYMS: Vec<Option<&'t CJBig2_Image>>,
    pub SBCOMBOP: JBig2ComposeOp,
    pub REFCORNER: JBig2Corner,
    pub SBHUFFFS: Option<&'t CJBig2_HuffmanTable>,
    pub SBHUFFDS: Option<&'t CJBig2_HuffmanTable>,
    pub SBHUFFDT: Option<&'t CJBig2_HuffmanTable>,
    pub SBHUFFRDW: Option<&'t CJBig2_HuffmanTable>,
    pub SBHUFFRDH: Option<&'t CJBig2_HuffmanTable>,
    pub SBHUFFRDX: Option<&'t CJBig2_HuffmanTable>,
    pub SBHUFFRDY: Option<&'t CJBig2_HuffmanTable>,
    pub SBHUFFRSIZE: Option<&'t CJBig2_HuffmanTable>,
    pub SBRAT: [i8; 4],
}

struct ComposeData {
    x: i32,
    y: i32,
    increment: u32,
}

impl<'t> CJBig2_TRDProc<'t> {
    pub fn new() -> Self {
        Self {
            SBHUFF: false,
            SBREFINE: false,
            SBRTEMPLATE: false,
            TRANSPOSED: false,
            SBDEFPIXEL: false,
            SBDSOFFSET: 0,
            SBW: 0,
            SBH: 0,
            SBNUMINSTANCES: 0,
            SBSTRIPS: 0,
            SBNUMSYMS: 0,
            SBSYMCODES: CJBig2_HuffmanTable::default(),
            SBSYMS: Vec::new(),
            SBCOMBOP: JBig2ComposeOp::JBIG2_COMPOSE_OR,
            REFCORNER: JBIG2_CORNER_BOTTOMLEFT,
            SBHUFFFS: None,
            SBHUFFDS: None,
            SBHUFFDT: None,
            SBHUFFRDW: None,
            SBHUFFRDH: None,
            SBHUFFRDX: None,
            SBHUFFRDY: None,
            SBHUFFRSIZE: None,
            SBRAT: [0; 4],
        }
    }

    pub fn DecodeHuffman(
        &mut self,
        pStream: &mut CJBig2_BitStream,
        grContexts: &mut [JBig2ArithCtx],
    ) -> Option<Box<CJBig2_Image>> {
        let mut SBREG = Box::new(CJBig2_Image::new(self.SBW as i32, self.SBH as i32));
        if !SBREG.has_data() {
            return None;
        }

        SBREG.Fill(self.SBDEFPIXEL);
        let mut INITIAL_STRIPT: i32 = 0;
        let pHuffmanDecoder = CJBig2_HuffmanDecoder::new();
        if pHuffmanDecoder.DecodeAValue(pStream, self.SBHUFFDT.unwrap(), &mut INITIAL_STRIPT) != 0 {
            return None;
        }

        let mut STRIPT = FX_SAFE_INT32::new(INITIAL_STRIPT);
        STRIPT *= self.SBSTRIPS;
        STRIPT = -STRIPT;
        let mut FIRSTS = FX_SAFE_INT32::new(0);
        let mut NINSTANCES: u32 = 0;
        while NINSTANCES < self.SBNUMINSTANCES {
            let mut INITIAL_DT: i32 = 0;
            if pHuffmanDecoder.DecodeAValue(pStream, self.SBHUFFDT.unwrap(), &mut INITIAL_DT) != 0 {
                return None;
            }

            let mut DT = FX_SAFE_INT32::new(INITIAL_DT);
            DT *= self.SBSTRIPS;
            STRIPT = STRIPT + DT;
            let mut bFirst = true;
            let mut CURS = FX_SAFE_INT32::new(0);
            loop {
                if bFirst {
                    let mut DFS: i32 = 0;
                    if pHuffmanDecoder.DecodeAValue(pStream, self.SBHUFFFS.unwrap(), &mut DFS) != 0
                    {
                        return None;
                    }

                    FIRSTS += DFS;
                    CURS = FIRSTS;
                    bFirst = false;
                } else {
                    let mut IDS: i32 = 0;
                    let nVal =
                        pHuffmanDecoder.DecodeAValue(pStream, self.SBHUFFDS.unwrap(), &mut IDS);
                    if nVal == kJBig2OOB {
                        break;
                    }

                    if nVal != 0 {
                        return None;
                    }

                    CURS += IDS;
                    CURS += self.SBDSOFFSET;
                }
                let mut CURT: u8 = 0;
                if self.SBSTRIPS != 1 {
                    let num_bits: u32 = std::cmp::max(1, CeilLog2(self.SBSTRIPS)) as u32;
                    let mut nVal: i32 = 0;
                    if pStream.readNBits_i32(num_bits, &mut nVal) != 0 {
                        return None;
                    }

                    CURT = nVal as u8;
                }
                let SAFE_TI: FX_SAFE_INT32 = STRIPT + CURT;
                if !SAFE_TI.IsValid() {
                    return None;
                }

                let TI: i32 = SAFE_TI.ValueOrDie();

                let mut IDI: i32 = 0;
                if pHuffmanDecoder.DecodeAValue(pStream, &self.SBSYMCODES, &mut IDI) != 0 {
                    return None;
                }

                let mut RI = false;
                if self.SBREFINE && pStream.read1Bit_bool(&mut RI) != 0 {
                    return None;
                }

                // The C++ code's `MaybeOwned<CJBig2_Image> IBI`.
                let IBI_owned: Option<Box<CJBig2_Image>>;
                let IBI: Option<&CJBig2_Image>;
                if !RI {
                    IBI = self.SBSYMS[IDI as usize];
                } else {
                    let mut RDWI: i32 = 0;
                    let mut RDHI: i32 = 0;
                    let mut RDXI: i32 = 0;
                    let mut RDYI: i32 = 0;
                    let mut HUFFRSIZE: i32 = 0;
                    if (pHuffmanDecoder.DecodeAValue(pStream, self.SBHUFFRDW.unwrap(), &mut RDWI)
                        != 0)
                        || (pHuffmanDecoder.DecodeAValue(
                            pStream,
                            self.SBHUFFRDH.unwrap(),
                            &mut RDHI,
                        ) != 0)
                        || (pHuffmanDecoder.DecodeAValue(
                            pStream,
                            self.SBHUFFRDX.unwrap(),
                            &mut RDXI,
                        ) != 0)
                        || (pHuffmanDecoder.DecodeAValue(
                            pStream,
                            self.SBHUFFRDY.unwrap(),
                            &mut RDYI,
                        ) != 0)
                        || (pHuffmanDecoder.DecodeAValue(
                            pStream,
                            self.SBHUFFRSIZE.unwrap(),
                            &mut HUFFRSIZE,
                        ) != 0)
                    {
                        return None;
                    }
                    pStream.alignByte();
                    let nTmp: u32 = pStream.getOffset();
                    let IBOI = self.SBSYMS[IDI as usize]?;

                    let WOI = CheckTRDDimension(IBOI.width() as u32, RDWI);
                    let HOI = CheckTRDDimension(IBOI.height() as u32, RDHI);
                    if WOI.is_none() || HOI.is_none() {
                        return None;
                    }

                    let GRREFERENCEDX = CheckTRDReferenceDimension(RDWI, 2, RDXI);
                    let GRREFERENCEDY = CheckTRDReferenceDimension(RDHI, 2, RDYI);
                    if GRREFERENCEDX.is_none() || GRREFERENCEDY.is_none() {
                        return None;
                    }

                    let mut pGRRD = CJBig2_GRRDProc::new();
                    pGRRD.GRW = WOI.unwrap();
                    pGRRD.GRH = HOI.unwrap();
                    pGRRD.GRTEMPLATE = self.SBRTEMPLATE;
                    pGRRD.GRREFERENCE = Some(IBOI);
                    pGRRD.GRREFERENCEDX = GRREFERENCEDX.unwrap();
                    pGRRD.GRREFERENCEDY = GRREFERENCEDY.unwrap();
                    pGRRD.TPGRON = false;
                    pGRRD.GRAT[0] = self.SBRAT[0];
                    pGRRD.GRAT[1] = self.SBRAT[1];
                    pGRRD.GRAT[2] = self.SBRAT[2];
                    pGRRD.GRAT[3] = self.SBRAT[3];

                    {
                        let mut pArithDecoder = CJBig2_ArithDecoder::new(pStream);
                        IBI_owned = pGRRD.Decode(&mut pArithDecoder, grContexts);
                    }
                    IBI = IBI_owned.as_deref();
                    #[allow(clippy::question_mark)]
                    if IBI.is_none() {
                        return None;
                    }

                    pStream.alignByte();
                    pStream.addOffset(2);
                    if HUFFRSIZE as u32 != pStream.getOffset().wrapping_sub(nTmp) {
                        return None;
                    }
                }
                let Some(IBI) = IBI else {
                    continue;
                };

                let WI: u32 = IBI.width() as u32;
                let HI: u32 = IBI.height() as u32;
                if !self.TRANSPOSED
                    && ((self.REFCORNER == JBIG2_CORNER_TOPRIGHT)
                        || (self.REFCORNER == JBIG2_CORNER_BOTTOMRIGHT))
                {
                    CURS += WI.wrapping_sub(1);
                } else if self.TRANSPOSED
                    && ((self.REFCORNER == JBIG2_CORNER_BOTTOMLEFT)
                        || (self.REFCORNER == JBIG2_CORNER_BOTTOMRIGHT))
                {
                    CURS += HI.wrapping_sub(1);
                }
                if !CURS.IsValid() {
                    return None;
                }

                let SI: i32 = CURS.ValueOrDie();
                let compose = self.GetComposeData(SI, TI, WI, HI);
                IBI.ComposeTo(&mut SBREG, compose.x as i64, compose.y as i64, self.SBCOMBOP);
                if compose.increment != 0 {
                    CURS += compose.increment;
                }
                NINSTANCES += 1;
            }
        }
        Some(SBREG)
    }

    pub fn DecodeArith(
        &mut self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        grContexts: &mut [JBig2ArithCtx],
        state: &mut JBig2IntDecoderState,
    ) -> Option<Box<CJBig2_Image>> {
        let mut SBREG = Box::new(CJBig2_Image::new(self.SBW as i32, self.SBH as i32));
        if !SBREG.has_data() {
            return None;
        }

        let pIADT = &mut state.IADT;
        let mut INITIAL_STRIPT: i32 = 0;
        if !pIADT.Decode(pArithDecoder, &mut INITIAL_STRIPT) {
            return None;
        }

        let pIAFS = &mut state.IAFS;
        let pIADS = &mut state.IADS;
        let pIAIT = &mut state.IAIT;
        let pIARI = &mut state.IARI;
        let pIARDW = &mut state.IARDW;
        let pIARDH = &mut state.IARDH;
        let pIARDX = &mut state.IARDX;
        let pIARDY = &mut state.IARDY;
        let pIAID = &mut state.IAID;

        SBREG.Fill(self.SBDEFPIXEL);

        let mut STRIPT = FX_SAFE_INT32::new(INITIAL_STRIPT);
        STRIPT *= self.SBSTRIPS;
        STRIPT = -STRIPT;
        let mut FIRSTS = FX_SAFE_INT32::new(0);
        let mut NINSTANCES: u32 = 0;
        while NINSTANCES < self.SBNUMINSTANCES {
            let mut CURS = FX_SAFE_INT32::new(0);
            let mut INITIAL_DT: i32 = 0;
            if !pIADT.Decode(pArithDecoder, &mut INITIAL_DT) {
                return None;
            }

            let mut DT = FX_SAFE_INT32::new(INITIAL_DT);
            DT *= self.SBSTRIPS;
            STRIPT = STRIPT + DT;
            let mut bFirst = true;
            loop {
                if bFirst {
                    let mut DFS: i32 = 0;
                    pIAFS.Decode(pArithDecoder, &mut DFS);
                    FIRSTS += DFS;
                    CURS = FIRSTS;
                    bFirst = false;
                } else {
                    let mut IDS: i32 = 0;
                    if !pIADS.Decode(pArithDecoder, &mut IDS) {
                        break;
                    }

                    CURS += IDS;
                    CURS += self.SBDSOFFSET;
                }
                if NINSTANCES >= self.SBNUMINSTANCES {
                    break;
                }

                let mut CURT: i32 = 0;
                if self.SBSTRIPS != 1 {
                    pIAIT.Decode(pArithDecoder, &mut CURT);
                }

                let SAFE_TI: FX_SAFE_INT32 = STRIPT + CURT;
                if !SAFE_TI.IsValid() {
                    return None;
                }

                let TI: i32 = SAFE_TI.ValueOrDie();
                let mut IDI: u32 = 0;
                pIAID.Decode(pArithDecoder, &mut IDI);
                if IDI >= self.SBNUMSYMS {
                    return None;
                }

                let mut RI: i32 = 0;
                if !self.SBREFINE {
                    RI = 0;
                } else {
                    pIARI.Decode(pArithDecoder, &mut RI);
                }

                // The C++ code's `MaybeOwned<CJBig2_Image> pIBI`.
                let pIBI_owned: Option<Box<CJBig2_Image>>;
                let pIBI: Option<&CJBig2_Image>;
                if RI == 0 {
                    pIBI = self.SBSYMS[IDI as usize];
                } else {
                    let mut RDWI: i32 = 0;
                    let mut RDHI: i32 = 0;
                    let mut RDXI: i32 = 0;
                    let mut RDYI: i32 = 0;
                    pIARDW.Decode(pArithDecoder, &mut RDWI);
                    pIARDH.Decode(pArithDecoder, &mut RDHI);
                    pIARDX.Decode(pArithDecoder, &mut RDXI);
                    pIARDY.Decode(pArithDecoder, &mut RDYI);
                    let Some(IBOI) = self.SBSYMS[IDI as usize] else {
                        return None;
                    };

                    let WOI = CheckTRDDimension(IBOI.width() as u32, RDWI);
                    let HOI = CheckTRDDimension(IBOI.height() as u32, RDHI);
                    if WOI.is_none() || HOI.is_none() {
                        return None;
                    }

                    let GRREFERENCEDX = CheckTRDReferenceDimension(RDWI, 1, RDXI);
                    let GRREFERENCEDY = CheckTRDReferenceDimension(RDHI, 1, RDYI);
                    if GRREFERENCEDX.is_none() || GRREFERENCEDY.is_none() {
                        return None;
                    }

                    let mut pGRRD = CJBig2_GRRDProc::new();
                    pGRRD.GRW = WOI.unwrap();
                    pGRRD.GRH = HOI.unwrap();
                    pGRRD.GRTEMPLATE = self.SBRTEMPLATE;
                    pGRRD.GRREFERENCE = Some(IBOI);
                    pGRRD.GRREFERENCEDX = GRREFERENCEDX.unwrap();
                    pGRRD.GRREFERENCEDY = GRREFERENCEDY.unwrap();
                    pGRRD.TPGRON = false;
                    pGRRD.GRAT[0] = self.SBRAT[0];
                    pGRRD.GRAT[1] = self.SBRAT[1];
                    pGRRD.GRAT[2] = self.SBRAT[2];
                    pGRRD.GRAT[3] = self.SBRAT[3];
                    pIBI_owned = pGRRD.Decode(pArithDecoder, grContexts);
                    pIBI = pIBI_owned.as_deref();
                }
                let Some(pIBI) = pIBI else {
                    return None;
                };

                let WI: u32 = pIBI.width() as u32;
                let HI: u32 = pIBI.height() as u32;
                if !self.TRANSPOSED
                    && ((self.REFCORNER == JBIG2_CORNER_TOPRIGHT)
                        || (self.REFCORNER == JBIG2_CORNER_BOTTOMRIGHT))
                {
                    CURS += WI.wrapping_sub(1);
                } else if self.TRANSPOSED
                    && ((self.REFCORNER == JBIG2_CORNER_BOTTOMLEFT)
                        || (self.REFCORNER == JBIG2_CORNER_BOTTOMRIGHT))
                {
                    CURS += HI.wrapping_sub(1);
                }
                if !CURS.IsValid() {
                    return None;
                }

                let SI: i32 = CURS.ValueOrDie();
                let compose = self.GetComposeData(SI, TI, WI, HI);
                pIBI.ComposeTo(&mut SBREG, compose.x as i64, compose.y as i64, self.SBCOMBOP);
                if compose.increment != 0 {
                    CURS += compose.increment;
                }
                NINSTANCES += 1;
            }
        }
        Some(SBREG)
    }

    fn GetComposeData(&self, SI: i32, TI: i32, WI: u32, HI: u32) -> ComposeData {
        let mut results = ComposeData { x: 0, y: 0, increment: 0 };
        // `SI - WI + 1` and so on are unsigned computations in the C++ code.
        let SI_minus_WI_plus_1 = (SI as u32).wrapping_sub(WI).wrapping_add(1) as i32;
        let SI_minus_HI_plus_1 = (SI as u32).wrapping_sub(HI).wrapping_add(1) as i32;
        let TI_minus_WI_plus_1 = (TI as u32).wrapping_sub(WI).wrapping_add(1) as i32;
        let TI_minus_HI_plus_1 = (TI as u32).wrapping_sub(HI).wrapping_add(1) as i32;
        if !self.TRANSPOSED {
            match self.REFCORNER {
                JBIG2_CORNER_TOPLEFT => {
                    results.x = SI;
                    results.y = TI;
                    results.increment = WI.wrapping_sub(1);
                }
                JBIG2_CORNER_TOPRIGHT => {
                    results.x = SI_minus_WI_plus_1;
                    results.y = TI;
                }
                JBIG2_CORNER_BOTTOMLEFT => {
                    results.x = SI;
                    results.y = TI_minus_HI_plus_1;
                    results.increment = WI.wrapping_sub(1);
                }
                JBIG2_CORNER_BOTTOMRIGHT => {
                    results.x = SI_minus_WI_plus_1;
                    results.y = TI_minus_HI_plus_1;
                }
            }
        } else {
            match self.REFCORNER {
                JBIG2_CORNER_TOPLEFT => {
                    results.x = TI;
                    results.y = SI;
                    results.increment = HI.wrapping_sub(1);
                }
                JBIG2_CORNER_TOPRIGHT => {
                    results.x = TI_minus_WI_plus_1;
                    results.y = SI;
                    results.increment = HI.wrapping_sub(1);
                }
                JBIG2_CORNER_BOTTOMLEFT => {
                    results.x = TI;
                    results.y = SI_minus_HI_plus_1;
                }
                JBIG2_CORNER_BOTTOMRIGHT => {
                    results.x = TI_minus_WI_plus_1;
                    results.y = SI_minus_HI_plus_1;
                }
            }
        }
        results
    }
}
