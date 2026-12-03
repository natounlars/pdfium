// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::jbig2_arith_decoder::{CJBig2_ArithDecoder, JBig2ArithCtx};
use crate::jbig2_image::{CJBig2_Image, JBig2Line};

pub struct CJBig2_GRRDProc<'r> {
    pub GRTEMPLATE: bool,
    pub TPGRON: bool,
    pub GRW: u32,
    pub GRH: u32,
    pub GRREFERENCEDX: i32,
    pub GRREFERENCEDY: i32,
    pub GRREFERENCE: Option<&'r CJBig2_Image>,
    pub GRAT: [i8; 4],
}

impl<'r> CJBig2_GRRDProc<'r> {
    pub fn new() -> Self {
        Self {
            GRTEMPLATE: false,
            TPGRON: false,
            GRW: 0,
            GRH: 0,
            GRREFERENCEDX: 0,
            GRREFERENCEDY: 0,
            GRREFERENCE: None,
            GRAT: [0; 4],
        }
    }

    pub fn Decode(
        &mut self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        grContexts: &mut [JBig2ArithCtx],
    ) -> Option<Box<CJBig2_Image>> {
        if !CJBig2_Image::IsValidImageSize(self.GRW as i32, self.GRH as i32) {
            return Some(Box::new(CJBig2_Image::new(self.GRW as i32, self.GRH as i32)));
        }

        let GRREFERENCE = self.GRREFERENCE.unwrap();
        if !self.GRTEMPLATE {
            if (self.GRAT[0] == -1)
                && (self.GRAT[1] == -1)
                && (self.GRAT[2] == -1)
                && (self.GRAT[3] == -1)
                && (self.GRREFERENCEDX == 0)
                && (self.GRW == GRREFERENCE.width() as u32)
            {
                return self.DecodeTemplate0Opt(pArithDecoder, grContexts);
            }
            return self.DecodeTemplate0Unopt(pArithDecoder, grContexts);
        }

        if (self.GRREFERENCEDX == 0) && (self.GRW == GRREFERENCE.width() as u32) {
            return self.DecodeTemplate1Opt(pArithDecoder, grContexts);
        }

        self.DecodeTemplate1Unopt(pArithDecoder, grContexts)
    }

    fn DecodeTemplate0Unopt(
        &mut self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        grContexts: &mut [JBig2ArithCtx],
    ) -> Option<Box<CJBig2_Image>> {
        let GRREFERENCE = self.GRREFERENCE.unwrap();
        let mut GRREG = Box::new(CJBig2_Image::new(self.GRW as i32, self.GRH as i32));
        if !GRREG.has_data() {
            return None;
        }

        GRREG.Fill(false);
        let mut LTP: i32 = 0;
        for h in 0..self.GRH {
            if self.TPGRON {
                if pArithDecoder.IsComplete() {
                    return None;
                }
                LTP ^= pArithDecoder.Decode(&mut grContexts[0x0010]);
            }

            let h = h as i32;
            let row_write: JBig2Line = GRREG.GetLine(h);
            let row_prev: JBig2Line = GRREG.GetLine(h - 1);
            let row_refs_dy: [JBig2Line; 3] = self.GetRowRefsDy(h);

            let mut lines: [u32; 5] = [0; 5];
            lines[0] = GRREG.GetPixel(1, row_prev) as u32;
            lines[0] |= (GRREG.GetPixel(0, row_prev) as u32) << 1;
            lines[1] = 0;
            let dx = self.GRREFERENCEDX;
            lines[2] =
                GRREFERENCE.GetPixel(dx.wrapping_neg().wrapping_add(1), row_refs_dy[0]) as u32;
            lines[2] |= (GRREFERENCE.GetPixel(dx.wrapping_neg(), row_refs_dy[0]) as u32) << 1;
            lines[3] =
                GRREFERENCE.GetPixel(dx.wrapping_neg().wrapping_add(1), row_refs_dy[1]) as u32;
            lines[3] |= (GRREFERENCE.GetPixel(dx.wrapping_neg(), row_refs_dy[1]) as u32) << 1;
            lines[3] |= (GRREFERENCE.GetPixel(dx.wrapping_neg().wrapping_sub(1), row_refs_dy[1])
                as u32)
                << 2;
            lines[4] =
                GRREFERENCE.GetPixel(dx.wrapping_neg().wrapping_add(1), row_refs_dy[2]) as u32;
            lines[4] |= (GRREFERENCE.GetPixel(dx.wrapping_neg(), row_refs_dy[2]) as u32) << 1;
            lines[4] |= (GRREFERENCE.GetPixel(dx.wrapping_neg().wrapping_sub(1), row_refs_dy[2])
                as u32)
                << 2;

            let row_ref_grat: JBig2Line = GRREFERENCE
                .GetLine(h.wrapping_sub(self.GRREFERENCEDY).wrapping_add(self.GRAT[3] as i32));
            let row_grat: JBig2Line = GRREG.GetLine(h.wrapping_add(self.GRAT[1] as i32));
            if LTP == 0 {
                for w in 0..self.GRW {
                    let CONTEXT = self.DecodeTemplate0UnoptCalculateContext(
                        &GRREG,
                        &lines,
                        w,
                        row_ref_grat,
                        row_grat,
                    );
                    if pArithDecoder.IsComplete() {
                        return None;
                    }

                    let bVal = pArithDecoder.Decode(&mut grContexts[CONTEXT as usize]);
                    self.DecodeTemplate0UnoptSetPixel(
                        &mut GRREG,
                        &mut lines,
                        w,
                        bVal,
                        &row_refs_dy,
                        row_prev,
                        row_write,
                    );
                }
            } else {
                let row_refs: [JBig2Line; 3] = self.GetRowRefs(h);
                for w in 0..self.GRW {
                    let mut bVal = GRREFERENCE.GetPixel(w as i32, row_refs[1]);
                    if !self.TPGRON || !self.TypicalPrediction(w as i32, bVal, &row_refs) {
                        let CONTEXT = self.DecodeTemplate0UnoptCalculateContext(
                            &GRREG,
                            &lines,
                            w,
                            row_ref_grat,
                            row_grat,
                        );
                        if pArithDecoder.IsComplete() {
                            return None;
                        }

                        bVal = pArithDecoder.Decode(&mut grContexts[CONTEXT as usize]);
                    }
                    self.DecodeTemplate0UnoptSetPixel(
                        &mut GRREG,
                        &mut lines,
                        w,
                        bVal,
                        &row_refs_dy,
                        row_prev,
                        row_write,
                    );
                }
            }
        }
        Some(GRREG)
    }

    fn DecodeTemplate0UnoptCalculateContext(
        &self,
        GRREG: &CJBig2_Image,
        lines: &[u32; 5],
        w: u32,
        row_ref_grat: JBig2Line,
        row_grat: JBig2Line,
    ) -> u32 {
        let w = w as i32;
        let mut CONTEXT: u32 = lines[4];
        CONTEXT |= lines[3] << 3;
        CONTEXT |= lines[2] << 6;
        CONTEXT |= (self.GRREFERENCE.unwrap().GetPixel(
            w.wrapping_sub(self.GRREFERENCEDX).wrapping_add(self.GRAT[2] as i32),
            row_ref_grat,
        ) as u32)
            << 8;
        CONTEXT |= lines[1] << 9;
        CONTEXT |= lines[0] << 10;
        CONTEXT |= (GRREG.GetPixel(w.wrapping_add(self.GRAT[0] as i32), row_grat) as u32) << 12;
        CONTEXT
    }

    fn DecodeTemplate0UnoptSetPixel(
        &self,
        GRREG: &mut CJBig2_Image,
        lines: &mut [u32; 5],
        w: u32,
        bVal: i32,
        row_refs_dy: &[JBig2Line; 3],
        row_prev: JBig2Line,
        row_write: JBig2Line,
    ) {
        let GRREFERENCE = self.GRREFERENCE.unwrap();
        let w = w as i32;
        GRREG.SetPixel(w, row_write, bVal);
        let w_dx: i32 = w.wrapping_sub(self.GRREFERENCEDX).wrapping_add(2);
        lines[0] = ((lines[0] << 1) | GRREG.GetPixel(w + 2, row_prev) as u32) & 0x03;
        lines[1] = ((lines[1] << 1) | bVal as u32) & 0x01;
        lines[2] = ((lines[2] << 1) | GRREFERENCE.GetPixel(w_dx, row_refs_dy[0]) as u32) & 0x03;
        lines[3] = ((lines[3] << 1) | GRREFERENCE.GetPixel(w_dx, row_refs_dy[1]) as u32) & 0x07;
        lines[4] = ((lines[4] << 1) | GRREFERENCE.GetPixel(w_dx, row_refs_dy[2]) as u32) & 0x07;
    }

    fn DecodeTemplate0Opt(
        &mut self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        grContexts: &mut [JBig2ArithCtx],
    ) -> Option<Box<CJBig2_Image>> {
        let GRREFERENCE = self.GRREFERENCE.unwrap();
        if !GRREFERENCE.has_data() {
            return None;
        }

        let iGRW = self.GRW as i32;
        let iGRH = self.GRH as i32;
        let mut GRREG = Box::new(CJBig2_Image::new(iGRW, iGRH));
        if !GRREG.has_data() {
            return None;
        }

        let mut LTP: i32 = 0;
        let GRWR: i32 = GRREFERENCE.width();
        let GRHR: i32 = GRREFERENCE.height();
        if self.GRREFERENCEDY < -GRHR + 1 || self.GRREFERENCEDY > GRHR - 1 {
            self.GRREFERENCEDY = 0;
        }
        for h in 0..iGRH {
            if self.TPGRON {
                if pArithDecoder.IsComplete() {
                    return None;
                }
                LTP ^= pArithDecoder.Decode(&mut grContexts[0x0010]);
            }

            let is_first_line = h == 0;
            let (row_write, row_prev_span) = GRREG.GetLineSpanMutAndPrev(h);
            let mut row_prev: &[u8] = &[];
            let mut line1: u32 = 0;
            if !is_first_line {
                row_prev = row_prev_span;
                line1 = (row_prev[0] as u32) << 4;
            }
            let reference_h: i32 = h - self.GRREFERENCEDY;
            let mut row_refs_dy: [&[u8]; 3] = [&[]; 3];
            let mut refs: [u32; 3] = [0; 3];
            if reference_h > 0 && reference_h < GRHR + 1 {
                row_refs_dy[0] = GRREFERENCE.GetLineSpan(reference_h - 1);
                refs[0] = row_refs_dy[0][0] as u32;
            }
            if reference_h > -1 && reference_h < GRHR {
                row_refs_dy[1] = GRREFERENCE.GetLineSpan(reference_h);
                refs[1] = row_refs_dy[1][0] as u32;
            }
            if reference_h > -2 && reference_h < GRHR - 1 {
                row_refs_dy[2] = GRREFERENCE.GetLineSpan(reference_h + 1);
                refs[2] = row_refs_dy[2][0] as u32;
            }

            if LTP == 0 {
                let mut CONTEXT: u32 = (line1 & 0x1c00)
                    | (refs[0] & 0x01c0)
                    | ((refs[1] >> 3) & 0x0038)
                    | ((refs[2] >> 6) & 0x0007);
                let mut w: i32 = 0;
                while w < iGRW {
                    let nBits: i32 = if iGRW - w > 8 { 8 } else { iGRW - w };
                    if !is_first_line {
                        line1 <<= 8;
                        if w + 8 < iGRW {
                            line1 |= (row_prev[(w / 8 + 1) as usize] as u32) << 4;
                        }
                    }
                    if h > GRHR + self.GRREFERENCEDY + 1 {
                        refs = [0; 3];
                    } else {
                        let next_w_in_bounds = w + 8 < GRWR;
                        for (row_ref_dy, r#ref) in row_refs_dy.iter().zip(refs.iter_mut()) {
                            if !row_ref_dy.is_empty() {
                                *r#ref <<= 8;
                                if next_w_in_bounds {
                                    *r#ref |= row_ref_dy[(w / 8 + 1) as usize] as u32;
                                }
                            }
                        }
                    }
                    let mut cVal: u8 = 0;
                    for k in 0..nBits {
                        let bVal = pArithDecoder.Decode(&mut grContexts[CONTEXT as usize]) as u32;
                        cVal |= (bVal << (7 - k)) as u8;
                        CONTEXT = ((CONTEXT & 0x0cdb) << 1)
                            | (bVal << 9)
                            | ((line1 >> (7 - k)) & 0x0400)
                            | ((refs[0] >> (7 - k)) & 0x0040)
                            | ((refs[1] >> (10 - k)) & 0x0008)
                            | ((refs[2] >> (13 - k)) & 0x0001);
                    }
                    row_write[(w / 8) as usize] = cVal;
                    w += 8;
                }
            } else {
                let row_refs: [JBig2Line; 3] = self.GetRowRefs(h);
                let mut CONTEXT: u32 = (line1 & 0x1c00)
                    | (refs[0] & 0x01c0)
                    | ((refs[1] >> 3) & 0x0038)
                    | ((refs[2] >> 6) & 0x0007);
                let mut w: i32 = 0;
                while w < iGRW {
                    let nBits: i32 = if iGRW - w > 8 { 8 } else { iGRW - w };
                    if !is_first_line {
                        line1 <<= 8;
                        if w + 8 < iGRW {
                            line1 |= (row_prev[(w / 8 + 1) as usize] as u32) << 4;
                        }
                    }
                    let next_w_in_bounds = w + 8 < GRWR;
                    for (row_ref_dy, r#ref) in row_refs_dy.iter().zip(refs.iter_mut()) {
                        if !row_ref_dy.is_empty() {
                            *r#ref <<= 8;
                            if next_w_in_bounds {
                                *r#ref |= row_ref_dy[(w / 8 + 1) as usize] as u32;
                            }
                        }
                    }
                    let mut cVal: u8 = 0;
                    for k in 0..nBits {
                        let mut bVal = GRREFERENCE.GetPixel(w + k, row_refs[1]);
                        if !self.TPGRON || !self.TypicalPrediction(w + k, bVal, &row_refs) {
                            if pArithDecoder.IsComplete() {
                                return None;
                            }

                            bVal = pArithDecoder.Decode(&mut grContexts[CONTEXT as usize]);
                        }
                        let bVal = bVal as u32;
                        cVal |= (bVal << (7 - k)) as u8;
                        CONTEXT = ((CONTEXT & 0x0cdb) << 1)
                            | (bVal << 9)
                            | ((line1 >> (7 - k)) & 0x0400)
                            | ((refs[0] >> (7 - k)) & 0x0040)
                            | ((refs[1] >> (10 - k)) & 0x0008)
                            | ((refs[2] >> (13 - k)) & 0x0001);
                    }
                    row_write[(w / 8) as usize] = cVal;
                    w += 8;
                }
            }
        }
        Some(GRREG)
    }

    fn DecodeTemplate1Unopt(
        &mut self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        grContexts: &mut [JBig2ArithCtx],
    ) -> Option<Box<CJBig2_Image>> {
        let GRREFERENCE = self.GRREFERENCE.unwrap();
        let mut GRREG = Box::new(CJBig2_Image::new(self.GRW as i32, self.GRH as i32));
        if !GRREG.has_data() {
            return None;
        }

        GRREG.Fill(false);
        let mut LTP: i32 = 0;
        for h in 0..self.GRH {
            if self.TPGRON {
                if pArithDecoder.IsComplete() {
                    return None;
                }
                LTP ^= pArithDecoder.Decode(&mut grContexts[0x0008]);
            }

            let h = h as i32;
            let row_write: JBig2Line = GRREG.GetLine(h);
            let row_prev: JBig2Line = GRREG.GetLine(h - 1);
            let row_refs_dy: [JBig2Line; 3] = self.GetRowRefsDy(h);
            let mut lines: [u32; 5] = [0; 5];
            let dx = self.GRREFERENCEDX;
            lines[0] = GRREG.GetPixel(1, row_prev) as u32;
            lines[0] |= (GRREG.GetPixel(0, row_prev) as u32) << 1;
            lines[0] |= (GRREG.GetPixel(-1, row_prev) as u32) << 2;
            lines[1] = 0;
            lines[2] = GRREFERENCE.GetPixel(dx.wrapping_neg(), row_refs_dy[0]) as u32;
            lines[2] = GRREFERENCE.GetPixel(dx.wrapping_neg(), row_refs_dy[0]) as u32;
            lines[3] =
                GRREFERENCE.GetPixel(dx.wrapping_neg().wrapping_add(1), row_refs_dy[1]) as u32;
            lines[3] |= (GRREFERENCE.GetPixel(dx.wrapping_neg(), row_refs_dy[1]) as u32) << 1;
            lines[3] |= (GRREFERENCE.GetPixel(dx.wrapping_neg().wrapping_sub(1), row_refs_dy[1])
                as u32)
                << 2;
            lines[4] =
                GRREFERENCE.GetPixel(dx.wrapping_neg().wrapping_add(1), row_refs_dy[2]) as u32;
            lines[4] |= (GRREFERENCE.GetPixel(dx.wrapping_neg(), row_refs_dy[2]) as u32) << 1;

            if LTP == 0 {
                for w in 0..self.GRW {
                    let w = w as i32;
                    let mut CONTEXT: u32 = lines[4];
                    CONTEXT |= lines[3] << 2;
                    CONTEXT |= lines[2] << 5;
                    CONTEXT |= lines[1] << 6;
                    CONTEXT |= lines[0] << 7;
                    if pArithDecoder.IsComplete() {
                        return None;
                    }
                    let bVal = pArithDecoder.Decode(&mut grContexts[CONTEXT as usize]);
                    GRREG.SetPixel(w, row_write, bVal);
                    let w_dx: i32 = w.wrapping_sub(self.GRREFERENCEDX).wrapping_add(1);
                    lines[0] = ((lines[0] << 1) | GRREG.GetPixel(w + 2, row_prev) as u32) & 0x07;
                    lines[1] = ((lines[1] << 1) | bVal as u32) & 0x01;
                    lines[2] = ((lines[2] << 1)
                        | GRREFERENCE.GetPixel(w_dx, row_refs_dy[0]) as u32)
                        & 0x01;
                    lines[3] = ((lines[3] << 1)
                        | GRREFERENCE.GetPixel(w_dx.wrapping_add(1), row_refs_dy[1]) as u32)
                        & 0x07;
                    lines[4] = ((lines[4] << 1)
                        | GRREFERENCE.GetPixel(w_dx.wrapping_add(1), row_refs_dy[2]) as u32)
                        & 0x03;
                }
            } else {
                let row_refs: [JBig2Line; 3] = self.GetRowRefs(h);
                for w in 0..self.GRW {
                    let w = w as i32;
                    let mut bVal = GRREFERENCE.GetPixel(w, row_refs[1]);
                    if !self.TPGRON || !self.TypicalPrediction(w, bVal, &row_refs) {
                        let mut CONTEXT: u32 = lines[4];
                        CONTEXT |= lines[3] << 2;
                        CONTEXT |= lines[2] << 5;
                        CONTEXT |= lines[1] << 6;
                        CONTEXT |= lines[0] << 7;
                        if pArithDecoder.IsComplete() {
                            return None;
                        }
                        bVal = pArithDecoder.Decode(&mut grContexts[CONTEXT as usize]);
                    }
                    GRREG.SetPixel(w, row_write, bVal);
                    let w_dx: i32 = w.wrapping_sub(self.GRREFERENCEDX).wrapping_add(1);
                    lines[0] = ((lines[0] << 1) | GRREG.GetPixel(w + 2, row_prev) as u32) & 0x07;
                    lines[1] = ((lines[1] << 1) | bVal as u32) & 0x01;
                    lines[2] = ((lines[2] << 1)
                        | GRREFERENCE.GetPixel(w_dx, row_refs_dy[0]) as u32)
                        & 0x01;
                    lines[3] = ((lines[3] << 1)
                        | GRREFERENCE.GetPixel(w_dx.wrapping_add(1), row_refs_dy[1]) as u32)
                        & 0x07;
                    lines[4] = ((lines[4] << 1)
                        | GRREFERENCE.GetPixel(w_dx.wrapping_add(1), row_refs_dy[2]) as u32)
                        & 0x03;
                }
            }
        }
        Some(GRREG)
    }

    fn DecodeTemplate1Opt(
        &mut self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        grContexts: &mut [JBig2ArithCtx],
    ) -> Option<Box<CJBig2_Image>> {
        let GRREFERENCE = self.GRREFERENCE.unwrap();
        if !GRREFERENCE.has_data() {
            return None;
        }

        let iGRW = self.GRW as i32;
        let iGRH = self.GRH as i32;
        let mut GRREG = Box::new(CJBig2_Image::new(iGRW, iGRH));
        if !GRREG.has_data() {
            return None;
        }

        let mut LTP: i32 = 0;
        let GRWR: i32 = GRREFERENCE.width();
        let GRHR: i32 = GRREFERENCE.height();
        if self.GRREFERENCEDY < -GRHR + 1 || self.GRREFERENCEDY > GRHR - 1 {
            self.GRREFERENCEDY = 0;
        }
        for h in 0..iGRH {
            if self.TPGRON {
                if pArithDecoder.IsComplete() {
                    return None;
                }

                LTP ^= pArithDecoder.Decode(&mut grContexts[0x0008]);
            }
            let is_first_line = h == 0;
            let (row_write, row_prev_span) = GRREG.GetLineSpanMutAndPrev(h);
            let mut row_prev: &[u8] = &[];
            let mut line1: u32 = 0;
            if !is_first_line {
                row_prev = row_prev_span;
                line1 = (row_prev[0] as u32) << 1;
            }
            let reference_h: i32 = h - self.GRREFERENCEDY;
            let mut row_refs_dy: [&[u8]; 3] = [&[]; 3];
            let mut refs: [u32; 3] = [0; 3];
            if reference_h > 0 && reference_h < GRHR + 1 {
                row_refs_dy[0] = GRREFERENCE.GetLineSpan(reference_h - 1);
                refs[0] = row_refs_dy[0][0] as u32;
            }
            if reference_h > -1 && reference_h < GRHR {
                row_refs_dy[1] = GRREFERENCE.GetLineSpan(reference_h);
                refs[1] = row_refs_dy[1][0] as u32;
            }
            if reference_h > -2 && reference_h < GRHR - 1 {
                row_refs_dy[2] = GRREFERENCE.GetLineSpan(reference_h + 1);
                refs[2] = row_refs_dy[2][0] as u32;
            }
            if LTP == 0 {
                let mut CONTEXT: u32 = (line1 & 0x0380)
                    | ((refs[0] >> 2) & 0x0020)
                    | ((refs[1] >> 4) & 0x001c)
                    | ((refs[2] >> 6) & 0x0003);
                let mut w: i32 = 0;
                while w < iGRW {
                    let nBits: i32 = if iGRW - w > 8 { 8 } else { iGRW - w };
                    if !is_first_line {
                        line1 <<= 8;
                        if w + 8 < iGRW {
                            line1 |= (row_prev[(w / 8 + 1) as usize] as u32) << 1;
                        }
                    }
                    let next_w_in_bounds = w + 8 < GRWR;
                    for (row_ref_dy, r#ref) in row_refs_dy.iter().zip(refs.iter_mut()) {
                        if !row_ref_dy.is_empty() {
                            *r#ref <<= 8;
                            if next_w_in_bounds {
                                *r#ref |= row_ref_dy[(w / 8 + 1) as usize] as u32;
                            }
                        }
                    }
                    let mut cVal: u8 = 0;
                    for k in 0..nBits {
                        let bVal = pArithDecoder.Decode(&mut grContexts[CONTEXT as usize]) as u32;
                        cVal |= (bVal << (7 - k)) as u8;
                        CONTEXT = ((CONTEXT & 0x018d) << 1)
                            | (bVal << 6)
                            | ((line1 >> (7 - k)) & 0x0080)
                            | ((refs[0] >> (9 - k)) & 0x0020)
                            | ((refs[1] >> (11 - k)) & 0x0004)
                            | ((refs[2] >> (13 - k)) & 0x0001);
                    }
                    row_write[(w / 8) as usize] = cVal;
                    w += 8;
                }
            } else {
                let row_refs: [JBig2Line; 3] = self.GetRowRefs(h);
                let mut CONTEXT: u32 = (line1 & 0x0380)
                    | ((refs[0] >> 2) & 0x0020)
                    | ((refs[1] >> 4) & 0x001c)
                    | ((refs[2] >> 6) & 0x0003);
                let mut w: i32 = 0;
                while w < iGRW {
                    let nBits: i32 = if iGRW - w > 8 { 8 } else { iGRW - w };
                    if !is_first_line {
                        line1 <<= 8;
                        if w + 8 < iGRW {
                            line1 |= (row_prev[(w / 8 + 1) as usize] as u32) << 1;
                        }
                    }
                    let next_w_in_bounds = w + 8 < GRWR;
                    for (row_ref_dy, r#ref) in row_refs_dy.iter().zip(refs.iter_mut()) {
                        if !row_ref_dy.is_empty() {
                            *r#ref <<= 8;
                            if next_w_in_bounds {
                                *r#ref |= row_ref_dy[(w / 8 + 1) as usize] as u32;
                            }
                        }
                    }
                    let mut cVal: u8 = 0;
                    for k in 0..nBits {
                        let mut bVal = GRREFERENCE.GetPixel(w + k, row_refs[1]);
                        if !self.TPGRON || !self.TypicalPrediction(w + k, bVal, &row_refs) {
                            if pArithDecoder.IsComplete() {
                                return None;
                            }

                            bVal = pArithDecoder.Decode(&mut grContexts[CONTEXT as usize]);
                        }
                        let bVal = bVal as u32;
                        cVal |= (bVal << (7 - k)) as u8;
                        CONTEXT = ((CONTEXT & 0x018d) << 1)
                            | (bVal << 6)
                            | ((line1 >> (7 - k)) & 0x0080)
                            | ((refs[0] >> (9 - k)) & 0x0020)
                            | ((refs[1] >> (11 - k)) & 0x0004)
                            | ((refs[2] >> (13 - k)) & 0x0001);
                    }
                    row_write[(w / 8) as usize] = cVal;
                    w += 8;
                }
            }
        }
        Some(GRREG)
    }

    fn GetRowRefs(&self, h: i32) -> [JBig2Line; 3] {
        let GRREFERENCE = self.GRREFERENCE.unwrap();
        [
            GRREFERENCE.GetLine(h.wrapping_sub(1)),
            GRREFERENCE.GetLine(h),
            GRREFERENCE.GetLine(h.wrapping_add(1)),
        ]
    }

    fn GetRowRefsDy(&self, h: i32) -> [JBig2Line; 3] {
        let GRREFERENCE = self.GRREFERENCE.unwrap();
        [
            GRREFERENCE.GetLine(h.wrapping_sub(self.GRREFERENCEDY).wrapping_sub(1)),
            GRREFERENCE.GetLine(h.wrapping_sub(self.GRREFERENCEDY)),
            GRREFERENCE.GetLine(h.wrapping_sub(self.GRREFERENCEDY).wrapping_add(1)),
        ]
    }

    fn TypicalPrediction(&self, x: i32, val: i32, row_refs: &[JBig2Line; 3]) -> bool {
        let GRREFERENCE = self.GRREFERENCE.unwrap();
        (val == GRREFERENCE.GetPixel(x - 1, row_refs[0]))
            && (val == GRREFERENCE.GetPixel(x, row_refs[0]))
            && (val == GRREFERENCE.GetPixel(x + 1, row_refs[0]))
            && (val == GRREFERENCE.GetPixel(x - 1, row_refs[1]))
            && (val == GRREFERENCE.GetPixel(x + 1, row_refs[1]))
            && (val == GRREFERENCE.GetPixel(x - 1, row_refs[2]))
            && (val == GRREFERENCE.GetPixel(x, row_refs[2]))
            && (val == GRREFERENCE.GetPixel(x + 1, row_refs[2]))
    }
}
