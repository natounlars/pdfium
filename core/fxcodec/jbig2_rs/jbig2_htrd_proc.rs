// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::{PauseIndicatorIface, FXCODEC_STATUS};
use crate::jbig2_arith_decoder::{CJBig2_ArithDecoder, JBig2ArithCtx};
use crate::jbig2_bit_stream::CJBig2_BitStream;
use crate::jbig2_grd_proc::{CJBig2_GRDProc, ProgressiveArithDecodeState};
use crate::jbig2_image::{CJBig2_Image, JBig2ComposeOp, JBig2Line};

pub struct CJBig2_HTRDProc<'p> {
    pub HBW: u32,
    pub HBH: u32,
    pub HMMR: bool,
    pub HTEMPLATE: u8,
    pub HNUMPATS: u32,
    pub HPATS: Option<&'p Vec<Option<Box<CJBig2_Image>>>>,
    pub HDEFPIXEL: bool,
    pub HCOMBOP: JBig2ComposeOp,
    pub HENABLESKIP: bool,
    pub HGW: u32,
    pub HGH: u32,
    pub HGX: i32,
    pub HGY: i32,
    pub HRX: u16,
    pub HRY: u16,
    pub HPW: u8,
    pub HPH: u8,
}

impl<'p> CJBig2_HTRDProc<'p> {
    pub fn new() -> Self {
        Self {
            HBW: 0,
            HBH: 0,
            HMMR: false,
            HTEMPLATE: 0,
            HNUMPATS: 0,
            HPATS: None,
            HDEFPIXEL: false,
            HCOMBOP: JBig2ComposeOp::JBIG2_COMPOSE_OR,
            HENABLESKIP: false,
            HGW: 0,
            HGH: 0,
            HGX: 0,
            HGY: 0,
            HRX: 0,
            HRY: 0,
            HPW: 0,
            HPH: 0,
        }
    }

    pub fn DecodeArith(
        &mut self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        gbContexts: &mut [JBig2ArithCtx],
        pPause: Option<&dyn PauseIndicatorIface>,
    ) -> Option<Box<CJBig2_Image>> {
        let mut HSKIP: Option<Box<CJBig2_Image>> = None;
        if self.HENABLESKIP {
            let mut skip = Box::new(CJBig2_Image::new(self.HGW as i32, self.HGH as i32));
            for mg in 0..self.HGH {
                let row_write: JBig2Line = skip.GetLine(mg as i32);
                // See comment in the inner-loop below re: casting.
                let row_x: i64 = self.HGX as i64 + (mg as i64) * self.HRY as i64;
                let row_y: i64 = self.HGY as i64 + (mg as i64) * self.HRX as i64;
                for ng in 0..self.HGW {
                    // The `>> 8` is an arithmetic shift per spec.  Cast mg, ng
                    // to int, else implicit conversions would evaluate it as
                    // unsigned shift. HGX / HGY are 32 bit, HRX / HRY 16, mg /
                    // ng 32. The result after >> 8 fits in about 42 bit;
                    // int64_t suffices.
                    let x: i64 = (row_x + (ng as i64) * self.HRX as i64) >> 8;
                    let y: i64 = (row_y - (ng as i64) * self.HRY as i64) >> 8;
                    let out_of_bounds = (x + self.HPW as i64 <= 0)
                        | (x >= (self.HBW as i32) as i64)
                        | (y + self.HPH as i64 <= 0)
                        | (y >= (self.HBH as i32) as i64);
                    skip.SetPixel(ng as i32, row_write, if out_of_bounds { 1 } else { 0 });
                }
            }
            HSKIP = Some(skip);
        }
        let mut HBPP: u32 = 1;
        while 1u32.wrapping_shl(HBPP) < self.HNUMPATS {
            HBPP += 1;
        }

        let mut GRD = CJBig2_GRDProc::new();
        GRD.MMR = self.HMMR;
        GRD.GBW = self.HGW;
        GRD.GBH = self.HGH;
        GRD.GBTEMPLATE = self.HTEMPLATE;
        GRD.TPGDON = false;
        GRD.USESKIP = self.HENABLESKIP;
        GRD.SKIP = HSKIP.as_deref();
        if self.HTEMPLATE <= 1 {
            GRD.GBAT[0] = 3;
        } else {
            GRD.GBAT[0] = 2;
        }
        GRD.GBAT[1] = -1;
        if GRD.GBTEMPLATE == 0 {
            GRD.GBAT[2] = -3;
            GRD.GBAT[3] = -1;
            GRD.GBAT[4] = 2;
            GRD.GBAT[5] = -2;
            GRD.GBAT[6] = -2;
            GRD.GBAT[7] = -2;
        }

        let GSBPP: u8 = HBPP as u8;
        let mut GSPLANES: Vec<Option<Box<CJBig2_Image>>> = Vec::new();
        GSPLANES.resize_with(GSBPP as usize, || None);
        let mut i: i32 = GSBPP as i32 - 1;
        while i >= 0 {
            let mut pImage: Option<Box<CJBig2_Image>> = None;
            {
                let mut state = ProgressiveArithDecodeState {
                    pImage: &mut pImage,
                    pArithDecoder: &mut *pArithDecoder,
                    gbContexts: &mut *gbContexts,
                    pPause: None,
                };

                let mut status = GRD.StartDecodeArith(&mut state);
                state.pPause = pPause;
                while status == FXCODEC_STATUS::kDecodeToBeContinued {
                    status = GRD.ContinueDecode(&mut state);
                }
            }
            GRD.FinishDecode();
            #[allow(clippy::question_mark)]
            if pImage.is_none() {
                return None;
            }

            GSPLANES[i as usize] = pImage;
            if i < GSBPP as i32 - 1 {
                let (planes, planes_above) = GSPLANES.split_at_mut(i as usize + 1);
                planes[i as usize].as_mut().unwrap().ComposeFrom(
                    0,
                    0,
                    planes_above[0].as_deref().unwrap(),
                    JBig2ComposeOp::JBIG2_COMPOSE_XOR,
                );
            }
            i -= 1;
        }
        self.DecodeImage(&GSPLANES)
    }

    pub fn DecodeMMR(&mut self, pStream: &mut CJBig2_BitStream) -> Option<Box<CJBig2_Image>> {
        let mut HBPP: u32 = 1;
        while 1u32.wrapping_shl(HBPP) < self.HNUMPATS {
            HBPP += 1;
        }

        let mut GRD = CJBig2_GRDProc::new();
        GRD.MMR = self.HMMR;
        GRD.GBW = self.HGW;
        GRD.GBH = self.HGH;

        let GSBPP: u8 = HBPP as u8;
        let mut GSPLANES: Vec<Option<Box<CJBig2_Image>>> = Vec::new();
        GSPLANES.resize_with(GSBPP as usize, || None);
        GRD.StartDecodeMMR(&mut GSPLANES[GSBPP as usize - 1], pStream);
        #[allow(clippy::question_mark)]
        if GSPLANES[GSBPP as usize - 1].is_none() {
            return None;
        }

        pStream.alignByte();
        pStream.addOffset(3);
        let mut J: i32 = GSBPP as i32 - 2;
        while J >= 0 {
            GRD.StartDecodeMMR(&mut GSPLANES[J as usize], pStream);
            #[allow(clippy::question_mark)]
            if GSPLANES[J as usize].is_none() {
                return None;
            }

            pStream.alignByte();
            pStream.addOffset(3);
            let (planes, planes_above) = GSPLANES.split_at_mut(J as usize + 1);
            planes[J as usize].as_mut().unwrap().ComposeFrom(
                0,
                0,
                planes_above[0].as_deref().unwrap(),
                JBig2ComposeOp::JBIG2_COMPOSE_XOR,
            );
            J -= 1;
        }
        self.DecodeImage(&GSPLANES)
    }

    fn DecodeImage(&mut self, GSPLANES: &[Option<Box<CJBig2_Image>>]) -> Option<Box<CJBig2_Image>> {
        let mut HTREG = Box::new(CJBig2_Image::new(self.HBW as i32, self.HBH as i32));
        if !HTREG.has_data() {
            return None;
        }

        let HPATS = self.HPATS.unwrap();
        HTREG.Fill(self.HDEFPIXEL);
        let mut rows: Vec<JBig2Line> = vec![JBig2Line::default(); GSPLANES.len()];
        for mg in 0..self.HGH {
            for (plane, row) in GSPLANES.iter().zip(rows.iter_mut()) {
                *row = plane.as_ref().unwrap().GetLine(mg as i32);
            }
            // See comment in the inner-loop below re: casting.
            let row_x: i64 = self.HGX as i64 + (mg as i64) * self.HRY as i64;
            let row_y: i64 = self.HGY as i64 + (mg as i64) * self.HRX as i64;
            for ng in 0..self.HGW {
                let mut gsval: u32 = 0;
                for i in 0..GSPLANES.len() {
                    gsval |=
                        (GSPLANES[i].as_ref().unwrap().GetPixel(ng as i32, rows[i]) as u32) << i;
                }
                let pat_index: u32 = std::cmp::min(gsval, self.HNUMPATS.wrapping_sub(1));
                // The `>> 8` is an arithmetic shift per spec.  Cast mg, ng to
                // int, else implicit conversions would evaluate it as unsigned
                // shift. HGX / HGY are 32 bit, HRX / HRY 16, mg / ng 32.
                // The result after >> 8 fits in about 42 bit; int64_t suffices.
                let x: i64 = (row_x + (ng as i64) * self.HRX as i64) >> 8;
                let y: i64 = (row_y - (ng as i64) * self.HRY as i64) >> 8;
                HPATS[pat_index as usize].as_ref().unwrap().ComposeTo(
                    &mut HTREG,
                    x,
                    y,
                    self.HCOMBOP,
                );
            }
        }
        Some(HTREG)
    }
}
