// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::{PauseIndicatorIface, FXCODEC_STATUS};
use crate::jbig2_arith_decoder::{CJBig2_ArithDecoder, JBig2ArithCtx};
use crate::jbig2_bit_stream::CJBig2_BitStream;
use crate::jbig2_define::kJBig2MaxImageSize;
use crate::jbig2_grd_proc::{CJBig2_GRDProc, ProgressiveArithDecodeState};
use crate::jbig2_image::CJBig2_Image;
use crate::jbig2_pattern_dict::CJBig2_PatternDict;

pub struct CJBig2_PDDProc {
    pub HDMMR: bool,
    pub HDPW: u8,
    pub HDPH: u8,
    pub GRAYMAX: u32,
    pub HDTEMPLATE: u8,
}

impl CJBig2_PDDProc {
    pub fn new() -> Self {
        Self { HDMMR: false, HDPW: 0, HDPH: 0, GRAYMAX: 0, HDTEMPLATE: 0 }
    }

    pub fn DecodeArith(
        &mut self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        gbContexts: &mut [JBig2ArithCtx],
        pPause: Option<&dyn PauseIndicatorIface>,
    ) -> Option<Box<CJBig2_PatternDict>> {
        let mut pGRD = self.CreateGRDProc()?;

        pGRD.GBTEMPLATE = self.HDTEMPLATE;
        pGRD.TPGDON = false;
        pGRD.USESKIP = false;
        pGRD.GBAT[0] = (-(self.HDPW as i32)) as i8;
        pGRD.GBAT[1] = 0;
        if pGRD.GBTEMPLATE == 0 {
            pGRD.GBAT[2] = -3;
            pGRD.GBAT[3] = -1;
            pGRD.GBAT[4] = 2;
            pGRD.GBAT[5] = -2;
            pGRD.GBAT[6] = -2;
            pGRD.GBAT[7] = -2;
        }
        let mut BHDC: Option<Box<CJBig2_Image>> = None;
        {
            let mut state = ProgressiveArithDecodeState {
                pImage: &mut BHDC,
                pArithDecoder,
                gbContexts,
                pPause: None,
            };

            let mut status = pGRD.StartDecodeArith(&mut state);
            state.pPause = pPause;
            while status == FXCODEC_STATUS::kDecodeToBeContinued {
                status = pGRD.ContinueDecode(&mut state);
            }
        }
        pGRD.FinishDecode();
        let BHDC = BHDC?;

        let mut dict = Box::new(CJBig2_PatternDict::new(self.GRAYMAX.wrapping_add(1)));
        for GRAY in 0..=self.GRAYMAX {
            dict.HDPATS[GRAY as usize] = Some(BHDC.SubImage(
                (self.HDPW as u32).wrapping_mul(GRAY) as i32,
                0,
                self.HDPW as i32,
                self.HDPH as i32,
            ));
        }
        Some(dict)
    }

    pub fn DecodeMMR(&mut self, pStream: &mut CJBig2_BitStream) -> Option<Box<CJBig2_PatternDict>> {
        let mut pGRD = self.CreateGRDProc()?;

        let mut BHDC: Option<Box<CJBig2_Image>> = None;
        pGRD.StartDecodeMMR(&mut BHDC, pStream);
        let BHDC = BHDC?;

        let mut dict = Box::new(CJBig2_PatternDict::new(self.GRAYMAX.wrapping_add(1)));
        for GRAY in 0..=self.GRAYMAX {
            dict.HDPATS[GRAY as usize] = Some(BHDC.SubImage(
                (self.HDPW as u32).wrapping_mul(GRAY) as i32,
                0,
                self.HDPW as i32,
                self.HDPH as i32,
            ));
        }
        Some(dict)
    }

    fn CreateGRDProc(&self) -> Option<Box<CJBig2_GRDProc<'static>>> {
        let width: u32 = self.GRAYMAX.wrapping_add(1).wrapping_mul(self.HDPW as u32);
        let height: u32 = self.HDPH as u32;
        if width > kJBig2MaxImageSize as u32 || height > kJBig2MaxImageSize as u32 {
            return None;
        }

        let mut pGRD = Box::new(CJBig2_GRDProc::new());
        pGRD.MMR = self.HDMMR;
        pGRD.GBW = width;
        pGRD.GBH = height;
        Some(pGRD)
    }
}
