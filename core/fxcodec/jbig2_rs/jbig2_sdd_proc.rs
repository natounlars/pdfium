// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use std::rc::Rc;

use crate::fxcrt::{CeilDiv_u32, CeilLog2, FX_SAFE_UINT32};
use crate::jbig2_arith_decoder::{CJBig2_ArithDecoder, JBig2ArithCtx};
use crate::jbig2_arith_int_decoder::CJBig2_ArithIntDecoder;
use crate::jbig2_bit_stream::CJBig2_BitStream;
use crate::jbig2_define::{kJBig2MaxImageSize, kJBig2OOB};
use crate::jbig2_grd_proc::CJBig2_GRDProc;
use crate::jbig2_grrd_proc::CJBig2_GRRDProc;
use crate::jbig2_huffman_decoder::CJBig2_HuffmanDecoder;
use crate::jbig2_huffman_table::CJBig2_HuffmanTable;
use crate::jbig2_image::{CJBig2_Image, JBig2ComposeOp};
use crate::jbig2_symbol_dict::{CJBig2_Symbol, CJBig2_SymbolDict};
use crate::jbig2_trd_proc::{CJBig2_TRDProc, JBig2Corner, JBig2IntDecoderState};

pub struct CJBig2_SDDProc<'h> {
    pub SDHUFF: bool,
    pub SDREFAGG: bool,
    pub SDRTEMPLATE: bool,
    pub SDTEMPLATE: u8,
    pub SDNUMINSYMS: u32,
    pub SDNUMNEWSYMS: u32,
    pub SDNUMEXSYMS: u32,
    // The symbols of the dictionaries this one refers to. It shares the ones it
    // exports with those dictionaries.
    pub SDINSYMS: Vec<Option<Rc<CJBig2_Symbol>>>,
    pub SDHUFFDH: Option<&'h CJBig2_HuffmanTable>,
    pub SDHUFFDW: Option<&'h CJBig2_HuffmanTable>,
    pub SDHUFFBMSIZE: Option<&'h CJBig2_HuffmanTable>,
    pub SDHUFFAGGINST: Option<&'h CJBig2_HuffmanTable>,
    pub SDAT: [i8; 8],
    pub SDRAT: [i8; 4],
}

impl<'h> CJBig2_SDDProc<'h> {
    pub fn new() -> Self {
        Self {
            SDHUFF: false,
            SDREFAGG: false,
            SDRTEMPLATE: false,
            SDTEMPLATE: 0,
            SDNUMINSYMS: 0,
            SDNUMNEWSYMS: 0,
            SDNUMEXSYMS: 0,
            SDINSYMS: Vec::new(),
            SDHUFFDH: None,
            SDHUFFDW: None,
            SDHUFFBMSIZE: None,
            SDHUFFAGGINST: None,
            SDAT: [0; 8],
            SDRAT: [0; 4],
        }
    }

    pub fn DecodeArith(
        &self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        gbContexts: &mut [JBig2ArithCtx],
        grContexts: &mut [JBig2ArithCtx],
    ) -> Option<Box<CJBig2_SymbolDict>> {
        let mut IADH = CJBig2_ArithIntDecoder::new();
        let mut IADW = CJBig2_ArithIntDecoder::new();
        let mut IAAI = CJBig2_ArithIntDecoder::new();
        let mut IAEX = CJBig2_ArithIntDecoder::new();

        let SBSYMCODELENA: u8 = CeilLog2(self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS));
        let mut ids = JBig2IntDecoderState::new(SBSYMCODELENA);

        let mut SDNEWSYMS: Vec<Option<Box<CJBig2_Image>>> = Vec::new();
        SDNEWSYMS.resize_with(self.SDNUMNEWSYMS as usize, || None);
        let mut HCHEIGHT: u32 = 0;
        let mut NSYMSDECODED: u32 = 0;
        while NSYMSDECODED < self.SDNUMNEWSYMS {
            let mut BS: Option<Box<CJBig2_Image>> = None;
            let mut HCDH: i32 = 0;
            IADH.Decode(pArithDecoder, &mut HCDH);
            HCHEIGHT = HCHEIGHT.wrapping_add(HCDH as u32);
            if (HCHEIGHT as i32) < 0 || (HCHEIGHT as i32) > kJBig2MaxImageSize {
                return None;
            }

            let mut SYMWIDTH: u32 = 0;
            loop {
                let mut DW: i32 = 0;
                if !IADW.Decode(pArithDecoder, &mut DW) {
                    break;
                }

                if NSYMSDECODED >= self.SDNUMNEWSYMS {
                    return None;
                }

                SYMWIDTH = SYMWIDTH.wrapping_add(DW as u32);
                if (SYMWIDTH as i32) < 0 || (SYMWIDTH as i32) > kJBig2MaxImageSize {
                    return None;
                }

                if HCHEIGHT == 0 || SYMWIDTH == 0 {
                    NSYMSDECODED += 1;
                    continue;
                }
                if !self.SDREFAGG {
                    let mut pGRD = CJBig2_GRDProc::new();
                    pGRD.MMR = false;
                    pGRD.GBW = SYMWIDTH;
                    pGRD.GBH = HCHEIGHT;
                    pGRD.GBTEMPLATE = self.SDTEMPLATE;
                    pGRD.TPGDON = false;
                    pGRD.USESKIP = false;
                    pGRD.GBAT[0] = self.SDAT[0];
                    pGRD.GBAT[1] = self.SDAT[1];
                    pGRD.GBAT[2] = self.SDAT[2];
                    pGRD.GBAT[3] = self.SDAT[3];
                    pGRD.GBAT[4] = self.SDAT[4];
                    pGRD.GBAT[5] = self.SDAT[5];
                    pGRD.GBAT[6] = self.SDAT[6];
                    pGRD.GBAT[7] = self.SDAT[7];
                    BS = pGRD.DecodeArith(pArithDecoder, gbContexts);
                    #[allow(clippy::question_mark)]
                    if BS.is_none() {
                        return None;
                    }
                } else {
                    let mut nTemp: i32 = 0;
                    IAAI.Decode(pArithDecoder, &mut nTemp);
                    let REFAGGNINST: u32 = nTemp as u32;
                    if REFAGGNINST > 1 {
                        // Huffman tables must not outlive |pDecoder|.
                        let SBHUFFFS = CJBig2_HuffmanTable::new_from_index(6);
                        let SBHUFFDS = CJBig2_HuffmanTable::new_from_index(8);
                        let SBHUFFDT = CJBig2_HuffmanTable::new_from_index(11);
                        let SBHUFFRDW = CJBig2_HuffmanTable::new_from_index(15);
                        let SBHUFFRDH = CJBig2_HuffmanTable::new_from_index(15);
                        let SBHUFFRDX = CJBig2_HuffmanTable::new_from_index(15);
                        let SBHUFFRDY = CJBig2_HuffmanTable::new_from_index(15);
                        let SBHUFFRSIZE = CJBig2_HuffmanTable::new_from_index(1);
                        let mut pDecoder = CJBig2_TRDProc::new();
                        pDecoder.SBHUFF = self.SDHUFF;
                        pDecoder.SBREFINE = true;
                        pDecoder.SBW = SYMWIDTH;
                        pDecoder.SBH = HCHEIGHT;
                        pDecoder.SBNUMINSTANCES = REFAGGNINST;
                        pDecoder.SBSTRIPS = 1;
                        pDecoder.SBNUMSYMS = self.SDNUMINSYMS.wrapping_add(NSYMSDECODED);
                        let mut SBSYMS: Vec<Option<&CJBig2_Image>> =
                            vec![None; pDecoder.SBNUMSYMS as usize];
                        for i in 0..pDecoder.SBNUMSYMS {
                            SBSYMS[i as usize] = self.GetImage(i, &SDNEWSYMS);
                        }
                        pDecoder.SBSYMS = SBSYMS;
                        pDecoder.SBDEFPIXEL = false;
                        pDecoder.SBCOMBOP = JBig2ComposeOp::JBIG2_COMPOSE_OR;
                        pDecoder.TRANSPOSED = false;
                        pDecoder.REFCORNER = JBig2Corner::JBIG2_CORNER_TOPLEFT;
                        pDecoder.SBDSOFFSET = 0;
                        pDecoder.SBHUFFFS = Some(&SBHUFFFS);
                        pDecoder.SBHUFFDS = Some(&SBHUFFDS);
                        pDecoder.SBHUFFDT = Some(&SBHUFFDT);
                        pDecoder.SBHUFFRDW = Some(&SBHUFFRDW);
                        pDecoder.SBHUFFRDH = Some(&SBHUFFRDH);
                        pDecoder.SBHUFFRDX = Some(&SBHUFFRDX);
                        pDecoder.SBHUFFRDY = Some(&SBHUFFRDY);
                        pDecoder.SBHUFFRSIZE = Some(&SBHUFFRSIZE);
                        pDecoder.SBRTEMPLATE = self.SDRTEMPLATE;
                        pDecoder.SBRAT[0] = self.SDRAT[0];
                        pDecoder.SBRAT[1] = self.SDRAT[1];
                        pDecoder.SBRAT[2] = self.SDRAT[2];
                        pDecoder.SBRAT[3] = self.SDRAT[3];
                        BS = pDecoder.DecodeArith(pArithDecoder, grContexts, &mut ids);
                        #[allow(clippy::question_mark)]
                        if BS.is_none() {
                            return None;
                        }
                    } else if REFAGGNINST == 1 {
                        let SBNUMSYMS: u32 = self.SDNUMINSYMS.wrapping_add(NSYMSDECODED);
                        let mut IDI: u32 = 0;
                        ids.IAID.Decode(pArithDecoder, &mut IDI);
                        if IDI >= SBNUMSYMS {
                            return None;
                        }

                        let sbsyms_idi = self.GetImage(IDI, &SDNEWSYMS)?;

                        let mut RDXI: i32 = 0;
                        let mut RDYI: i32 = 0;
                        ids.IARDX.Decode(pArithDecoder, &mut RDXI);
                        ids.IARDY.Decode(pArithDecoder, &mut RDYI);

                        let mut pGRRD = CJBig2_GRRDProc::new();
                        pGRRD.GRW = SYMWIDTH;
                        pGRRD.GRH = HCHEIGHT;
                        pGRRD.GRTEMPLATE = self.SDRTEMPLATE;
                        pGRRD.GRREFERENCE = Some(sbsyms_idi);
                        pGRRD.GRREFERENCEDX = RDXI;
                        pGRRD.GRREFERENCEDY = RDYI;
                        pGRRD.TPGRON = false;
                        pGRRD.GRAT[0] = self.SDRAT[0];
                        pGRRD.GRAT[1] = self.SDRAT[1];
                        pGRRD.GRAT[2] = self.SDRAT[2];
                        pGRRD.GRAT[3] = self.SDRAT[3];
                        BS = pGRRD.Decode(pArithDecoder, grContexts);
                        #[allow(clippy::question_mark)]
                        if BS.is_none() {
                            return None;
                        }
                    }
                }
                SDNEWSYMS[NSYMSDECODED as usize] = BS.take();
                NSYMSDECODED += 1;
            }
        }

        let mut EXFLAGS: Vec<bool> = Vec::new();
        EXFLAGS.resize(self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS) as usize, false);
        let mut CUREXFLAG = false;
        let mut EXINDEX: u32 = 0;
        let mut num_ex_syms: u32 = 0;
        while EXINDEX < self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS) {
            let mut nTemp: i32 = 0;
            IAEX.Decode(pArithDecoder, &mut nTemp);
            let EXRUNLENGTH: u32 = nTemp as u32;
            let mut new_ex_size = FX_SAFE_UINT32::new(EXINDEX);
            new_ex_size += EXRUNLENGTH;
            if !new_ex_size.IsValid()
                || new_ex_size.ValueOrDie() > self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS)
            {
                return None;
            }

            if CUREXFLAG {
                num_ex_syms = num_ex_syms.wrapping_add(EXRUNLENGTH);
            }
            EXFLAGS[EXINDEX as usize..][..EXRUNLENGTH as usize].fill(CUREXFLAG);
            EXINDEX = new_ex_size.ValueOrDie();
            CUREXFLAG = !CUREXFLAG;
        }
        if num_ex_syms > self.SDNUMEXSYMS {
            return None;
        }

        let mut dict = Box::new(CJBig2_SymbolDict::new());
        let mut j: u32 = 0;
        for i in 0..self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS) {
            if !EXFLAGS[i as usize] || j >= self.SDNUMEXSYMS {
                continue;
            }
            if i < self.SDNUMINSYMS {
                dict.AddSymbol(self.SDINSYMS[i as usize].clone());
            } else {
                dict.AddImage(SDNEWSYMS[(i - self.SDNUMINSYMS) as usize].take());
            }
            j += 1;
        }
        Some(dict)
    }

    pub fn DecodeHuffman(
        &self,
        pStream: &mut CJBig2_BitStream,
        _gbContexts: &mut [JBig2ArithCtx],
        grContexts: &mut [JBig2ArithCtx],
    ) -> Option<Box<CJBig2_SymbolDict>> {
        let pHuffmanDecoder = CJBig2_HuffmanDecoder::new();
        let mut SDNEWSYMS: Vec<Option<Box<CJBig2_Image>>> = Vec::new();
        SDNEWSYMS.resize_with(self.SDNUMNEWSYMS as usize, || None);
        let mut SDNEWSYMWIDTHS: Vec<u32> = Vec::new();
        if !self.SDREFAGG {
            SDNEWSYMWIDTHS.resize(self.SDNUMNEWSYMS as usize, 0);
        }
        let mut HCHEIGHT: u32 = 0;
        let mut NSYMSDECODED: u32 = 0;
        let mut BS: Option<Box<CJBig2_Image>>;
        while NSYMSDECODED < self.SDNUMNEWSYMS {
            let mut HCDH: i32 = 0;
            if pHuffmanDecoder.DecodeAValue(pStream, self.SDHUFFDH.unwrap(), &mut HCDH) != 0 {
                return None;
            }

            HCHEIGHT = HCHEIGHT.wrapping_add(HCDH as u32);
            if (HCHEIGHT as i32) < 0 || (HCHEIGHT as i32) > kJBig2MaxImageSize {
                return None;
            }

            let mut SYMWIDTH: u32 = 0;
            let mut TOTWIDTH: u32 = 0;
            let HCFIRSTSYM: u32 = NSYMSDECODED;
            loop {
                let mut DW: i32 = 0;
                let mut nVal: i32 =
                    pHuffmanDecoder.DecodeAValue(pStream, self.SDHUFFDW.unwrap(), &mut DW);
                if nVal == kJBig2OOB {
                    break;
                }
                if nVal != 0 {
                    return None;
                }
                if NSYMSDECODED >= self.SDNUMNEWSYMS {
                    return None;
                }

                SYMWIDTH = SYMWIDTH.wrapping_add(DW as u32);
                if (SYMWIDTH as i32) < 0 || (SYMWIDTH as i32) > kJBig2MaxImageSize {
                    return None;
                }

                TOTWIDTH = TOTWIDTH.wrapping_add(SYMWIDTH);
                if HCHEIGHT == 0 || SYMWIDTH == 0 {
                    NSYMSDECODED += 1;
                    continue;
                }
                if self.SDREFAGG {
                    let mut nTemp: i32 = 0;
                    if pHuffmanDecoder.DecodeAValue(
                        pStream,
                        self.SDHUFFAGGINST.unwrap(),
                        &mut nTemp,
                    ) != 0
                    {
                        return None;
                    }
                    let REFAGGNINST: u32 = nTemp as u32;
                    BS = None;
                    if REFAGGNINST > 1 {
                        // Huffman tables must outlive |pDecoder|.
                        let SBHUFFFS = CJBig2_HuffmanTable::new_from_index(6);
                        let SBHUFFDS = CJBig2_HuffmanTable::new_from_index(8);
                        let SBHUFFDT = CJBig2_HuffmanTable::new_from_index(11);
                        let SBHUFFRDW = CJBig2_HuffmanTable::new_from_index(15);
                        let SBHUFFRDH = CJBig2_HuffmanTable::new_from_index(15);
                        let SBHUFFRDX = CJBig2_HuffmanTable::new_from_index(15);
                        let SBHUFFRDY = CJBig2_HuffmanTable::new_from_index(15);
                        let SBHUFFRSIZE = CJBig2_HuffmanTable::new_from_index(1);
                        let mut pDecoder = CJBig2_TRDProc::new();
                        pDecoder.SBHUFF = self.SDHUFF;
                        pDecoder.SBREFINE = true;
                        pDecoder.SBW = SYMWIDTH;
                        pDecoder.SBH = HCHEIGHT;
                        pDecoder.SBNUMINSTANCES = REFAGGNINST;
                        pDecoder.SBSTRIPS = 1;
                        pDecoder.SBNUMSYMS = self.SDNUMINSYMS.wrapping_add(NSYMSDECODED);
                        let SBSYMCODELEN: u8 = std::cmp::max(
                            1,
                            CeilLog2(self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS)),
                        );
                        let SBSYMCODES: Vec<u8> =
                            vec![/*value=*/ SBSYMCODELEN; /*count=*/ pDecoder.SBNUMSYMS as usize];
                        pDecoder.SBSYMCODES =
                            CJBig2_HuffmanTable::new_from_prefix_lengths(&SBSYMCODES);
                        debug_assert!(pDecoder.SBSYMCODES.IsOK());
                        let mut SBSYMS: Vec<Option<&CJBig2_Image>> =
                            vec![None; pDecoder.SBNUMSYMS as usize];
                        for i in 0..pDecoder.SBNUMSYMS {
                            SBSYMS[i as usize] = self.GetImage(i, &SDNEWSYMS);
                        }
                        pDecoder.SBSYMS = SBSYMS;
                        pDecoder.SBDEFPIXEL = false;
                        pDecoder.SBCOMBOP = JBig2ComposeOp::JBIG2_COMPOSE_OR;
                        pDecoder.TRANSPOSED = false;
                        pDecoder.REFCORNER = JBig2Corner::JBIG2_CORNER_TOPLEFT;
                        pDecoder.SBDSOFFSET = 0;
                        pDecoder.SBHUFFFS = Some(&SBHUFFFS);
                        pDecoder.SBHUFFDS = Some(&SBHUFFDS);
                        pDecoder.SBHUFFDT = Some(&SBHUFFDT);
                        pDecoder.SBHUFFRDW = Some(&SBHUFFRDW);
                        pDecoder.SBHUFFRDH = Some(&SBHUFFRDH);
                        pDecoder.SBHUFFRDX = Some(&SBHUFFRDX);
                        pDecoder.SBHUFFRDY = Some(&SBHUFFRDY);
                        pDecoder.SBHUFFRSIZE = Some(&SBHUFFRSIZE);
                        pDecoder.SBRTEMPLATE = self.SDRTEMPLATE;
                        pDecoder.SBRAT[0] = self.SDRAT[0];
                        pDecoder.SBRAT[1] = self.SDRAT[1];
                        pDecoder.SBRAT[2] = self.SDRAT[2];
                        pDecoder.SBRAT[3] = self.SDRAT[3];
                        BS = pDecoder.DecodeHuffman(pStream, grContexts);
                        #[allow(clippy::question_mark)]
                        if BS.is_none() {
                            return None;
                        }
                    } else if REFAGGNINST == 1 {
                        let SBSYMCODELEN: u8 = std::cmp::max(
                            1,
                            CeilLog2(self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS)),
                        );

                        let mut IDI: u32 = 0;
                        if pStream.readNBits(SBSYMCODELEN as u32, &mut IDI) != 0 {
                            return None;
                        }

                        let SBNUMSYMS: u32 = self.SDNUMINSYMS.wrapping_add(NSYMSDECODED);
                        if IDI >= SBNUMSYMS {
                            return None;
                        }

                        let sbsyms_idi = self.GetImage(IDI, &SDNEWSYMS)?;

                        let SBHUFFRDXRDY = CJBig2_HuffmanTable::new_from_index(15);
                        let SBHUFFRSIZE = CJBig2_HuffmanTable::new_from_index(1);
                        let mut RDXI: i32 = 0;
                        let mut RDYI: i32 = 0;
                        if (pHuffmanDecoder.DecodeAValue(pStream, &SBHUFFRDXRDY, &mut RDXI) != 0)
                            || (pHuffmanDecoder.DecodeAValue(pStream, &SBHUFFRDXRDY, &mut RDYI)
                                != 0)
                            || (pHuffmanDecoder.DecodeAValue(pStream, &SBHUFFRSIZE, &mut nVal) != 0)
                        {
                            return None;
                        }

                        pStream.alignByte();
                        let offset_before_grr: u32 = pStream.getOffset();

                        let mut pGRRD = CJBig2_GRRDProc::new();
                        pGRRD.GRW = SYMWIDTH;
                        pGRRD.GRH = HCHEIGHT;
                        pGRRD.GRTEMPLATE = self.SDRTEMPLATE;
                        pGRRD.GRREFERENCE = Some(sbsyms_idi);
                        pGRRD.GRREFERENCEDX = RDXI;
                        pGRRD.GRREFERENCEDY = RDYI;
                        pGRRD.TPGRON = false;
                        pGRRD.GRAT[0] = self.SDRAT[0];
                        pGRRD.GRAT[1] = self.SDRAT[1];
                        pGRRD.GRAT[2] = self.SDRAT[2];
                        pGRRD.GRAT[3] = self.SDRAT[3];
                        {
                            let mut pArithDecoder = CJBig2_ArithDecoder::new(pStream);
                            BS = pGRRD.Decode(&mut pArithDecoder, grContexts);
                        }
                        #[allow(clippy::question_mark)]
                        if BS.is_none() {
                            return None;
                        }

                        pStream.alignByte();
                        pStream.addOffset(2);
                        if nVal as u32 != pStream.getOffset().wrapping_sub(offset_before_grr) {
                            return None;
                        }
                    }
                    SDNEWSYMS[NSYMSDECODED as usize] = BS.take();
                }
                if !self.SDREFAGG {
                    SDNEWSYMWIDTHS[NSYMSDECODED as usize] = SYMWIDTH;
                }
                NSYMSDECODED += 1;
            }
            if !self.SDREFAGG {
                let mut nTemp: i32 = 0;
                if pHuffmanDecoder.DecodeAValue(pStream, self.SDHUFFBMSIZE.unwrap(), &mut nTemp)
                    != 0
                {
                    return None;
                }
                let BMSIZE: u32 = nTemp as u32;
                pStream.alignByte();
                let mut BHC: Option<Box<CJBig2_Image>> = None;
                if BMSIZE == 0 {
                    if (TOTWIDTH as i32) > kJBig2MaxImageSize {
                        return None;
                    }

                    let stride: u32 = CeilDiv_u32(TOTWIDTH, 8);
                    let mut safe_image_size = FX_SAFE_UINT32::new(stride);
                    safe_image_size *= HCHEIGHT;
                    if !safe_image_size.IsValid()
                        || pStream.getByteLeft() < safe_image_size.ValueOrDie()
                    {
                        return None;
                    }

                    let mut image = Box::new(CJBig2_Image::new(TOTWIDTH as i32, HCHEIGHT as i32));
                    for i in 0..HCHEIGHT {
                        // fxcrt::spancpy()
                        image.GetLineSpanMut(i as i32)[..stride as usize]
                            .copy_from_slice(pStream.getCurrentSpan(stride));
                        pStream.addOffset(stride);
                    }
                    BHC = Some(image);
                } else {
                    let mut pGRD = CJBig2_GRDProc::new();
                    pGRD.MMR = true;
                    pGRD.GBW = TOTWIDTH;
                    pGRD.GBH = HCHEIGHT;
                    pGRD.StartDecodeMMR(&mut BHC, pStream);
                    pStream.alignByte();
                }
                let Some(BHC) = BHC else {
                    continue;
                };

                let mut nTmp: u32 = 0;
                for i in HCFIRSTSYM..NSYMSDECODED {
                    SDNEWSYMS[i as usize] = Some(BHC.SubImage(
                        nTmp as i32,
                        0,
                        SDNEWSYMWIDTHS[i as usize] as i32,
                        HCHEIGHT as i32,
                    ));
                    nTmp = nTmp.wrapping_add(SDNEWSYMWIDTHS[i as usize]);
                }
            }
        }

        let pTable = CJBig2_HuffmanTable::new_from_index(1);
        let mut EXFLAGS: Vec<bool> = Vec::new();
        EXFLAGS.resize(self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS) as usize, false);
        let mut CUREXFLAG = false;
        let mut EXINDEX: u32 = 0;
        let mut num_ex_syms: u32 = 0;
        while EXINDEX < self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS) {
            let mut nTemp: i32 = 0;
            if pHuffmanDecoder.DecodeAValue(pStream, &pTable, &mut nTemp) != 0 {
                return None;
            }
            let EXRUNLENGTH: u32 = nTemp as u32;

            let mut new_ex_size = FX_SAFE_UINT32::new(EXINDEX);
            new_ex_size += EXRUNLENGTH;
            if !new_ex_size.IsValid()
                || new_ex_size.ValueOrDie() > self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS)
            {
                return None;
            }

            if CUREXFLAG {
                num_ex_syms = num_ex_syms.wrapping_add(EXRUNLENGTH);
            }
            EXFLAGS[EXINDEX as usize..][..EXRUNLENGTH as usize].fill(CUREXFLAG);
            EXINDEX = new_ex_size.ValueOrDie();
            CUREXFLAG = !CUREXFLAG;
        }
        if num_ex_syms > self.SDNUMEXSYMS {
            return None;
        }

        let mut dict = Box::new(CJBig2_SymbolDict::new());
        let mut j: u32 = 0;
        for i in 0..self.SDNUMINSYMS.wrapping_add(self.SDNUMNEWSYMS) {
            if !EXFLAGS[i as usize] || j >= self.SDNUMEXSYMS {
                continue;
            }
            if i < self.SDNUMINSYMS {
                dict.AddSymbol(self.SDINSYMS[i as usize].clone());
            } else {
                dict.AddImage(SDNEWSYMS[(i - self.SDNUMINSYMS) as usize].take());
            }
            j += 1;
        }
        Some(dict)
    }

    // Reads from `SDINSYMS` if `i` is in-bounds. Otherwise, reduce `i` by
    // `SDNUMINSYMS` and read from `new_syms` at the new index.
    fn GetImage<'x>(
        &'x self,
        i: u32,
        new_syms: &'x [Option<Box<CJBig2_Image>>],
    ) -> Option<&'x CJBig2_Image> {
        if i >= self.SDNUMINSYMS {
            return new_syms[(i - self.SDNUMINSYMS) as usize].as_deref();
        }
        self.SDINSYMS[i as usize].as_ref().map(|symbol| symbol.image())
    }
}
