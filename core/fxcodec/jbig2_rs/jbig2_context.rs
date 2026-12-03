// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use std::cell::OnceCell;
use std::rc::Rc;

use crate::fxcrt::{
    CeilDiv_i32, CeilLog2, PauseIndicatorIface, FXCODEC_STATUS, FX_SAFE_INT32, FX_SAFE_UINT32,
};
use crate::jbig2_arith_decoder::{CJBig2_ArithDecoder, CJBig2_ArithDecoderState, JBig2ArithCtx};
use crate::jbig2_bit_stream::CJBig2_BitStream;
use crate::jbig2_define::{
    kJBig2MaxExportSymbols, kJBig2MaxNewSymbols, kJBig2MaxPatternIndex,
    kJBig2MaxReferredSegmentCount, JBig2RegionInfo,
};
use crate::jbig2_grd_proc::{CJBig2_GRDProc, ProgressiveArithDecodeState};
use crate::jbig2_grrd_proc::CJBig2_GRRDProc;
use crate::jbig2_htrd_proc::CJBig2_HTRDProc;
use crate::jbig2_huffman_decoder::CJBig2_HuffmanDecoder;
use crate::jbig2_huffman_table::CJBig2_HuffmanTable;
use crate::jbig2_image::{CJBig2_Image, CJBig2_ImageBase, JBig2ComposeOp};
use crate::jbig2_page::JBig2PageInfo;
use crate::jbig2_pdd_proc::CJBig2_PDDProc;
use crate::jbig2_sdd_proc::CJBig2_SDDProc;
use crate::jbig2_segment::{CJBig2_Segment, JBig2_ResultType::*, JBig2_SegmentState::*};
use crate::jbig2_symbol_dict::CJBig2_Symbol;
use crate::jbig2_trd_proc::{CJBig2_TRDProc, JBig2Corner, JBig2IntDecoderState};

const kMinSegmentSize: u32 = 11;

fn GetHuffContextSize(val: u8) -> usize {
    if val == 0 {
        65536
    } else if val == 1 {
        8192
    } else {
        1024
    }
}

fn GetRefAggContextSize(val: bool) -> usize {
    if val {
        1024
    } else {
        8192
    }
}

fn GetComposeOp(flags: u8) -> JBig2ComposeOp {
    if (flags & 0x07) == 4 {
        return JBig2ComposeOp::JBIG2_COMPOSE_REPLACE;
    }
    JBig2ComposeOp::from_u8(flags & 0x03)
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub enum JBig2_Result {
    kSuccess,
    kFailure,
    kEndReached,
}

// `'a` is how long the data that the context decodes, and the buffer that it
// decodes into, live. The C++ class refers to both without the compiler
// checking that.
pub struct CJBig2_Context<'a> {
    global_context_: Option<Rc<CJBig2_Context<'static>>>,
    stream_: CJBig2_BitStream<'a>,
    segment_list_: Vec<Box<CJBig2_Segment>>,
    page_info_list_: Vec<Box<JBig2PageInfo>>,
    page_: Option<Box<CJBig2_ImageBase<'a>>>,
    // The C++ code fills this in lazily too, from a non-const function. Here,
    // the tables are handed out while other fields are being changed, so this
    // needs interior mutability.
    huffman_tables_: Vec<OnceCell<Box<CJBig2_HuffmanTable>>>,
    in_page_: bool,
    buf_specified_: bool,
    pause_step_: i32,
    processing_status_: FXCODEC_STATUS,
    gb_contexts_: Vec<JBig2ArithCtx>,
    // The C++ code has a CJBig2_ArithDecoder here, see
    // CJBig2_ArithDecoderState.
    arith_decoder_: Option<CJBig2_ArithDecoderState>,
    grd_: Option<Box<CJBig2_GRDProc<'static>>>,
    segment_: Option<Box<CJBig2_Segment>>,
    offset_: u32,
    ri_: JBig2RegionInfo,
    reject_large_regions_when_fuzzing_: bool,
}

// CJBig2_Context::FindSegmentByNumber() in the C++ code. This takes the two
// fields it needs instead of the whole context, so that callers can change
// the context's other fields while they use the segment it returns.
fn FindSegmentByNumber<'x>(
    global_context_: &'x Option<Rc<CJBig2_Context<'static>>>,
    segment_list_: &'x [Box<CJBig2_Segment>],
    dwNumber: u32,
) -> Option<&'x CJBig2_Segment> {
    if let Some(global_context_) = global_context_ {
        let pSeg = FindSegmentByNumber(
            &global_context_.global_context_,
            &global_context_.segment_list_,
            dwNumber,
        );
        if pSeg.is_some() {
            return pSeg;
        }
    }
    for pSeg in segment_list_ {
        if pSeg.number_ == dwNumber {
            return Some(pSeg);
        }
    }
    None
}

// CJBig2_Context::FindReferredTableSegmentByIndex() in the C++ code, see
// FindSegmentByNumber().
fn FindReferredTableSegmentByIndex<'x>(
    global_context_: &'x Option<Rc<CJBig2_Context<'static>>>,
    segment_list_: &'x [Box<CJBig2_Segment>],
    pSegment: &CJBig2_Segment,
    nIndex: i32,
) -> Option<&'x CJBig2_Segment> {
    const kTableType: u8 = 53;
    let mut count: i32 = 0;
    for i in 0..pSegment.referred_to_segment_count_ {
        let pSeg = FindSegmentByNumber(
            global_context_,
            segment_list_,
            pSegment.referred_to_segment_numbers_[i as usize],
        );
        if let Some(pSeg) = pSeg {
            if pSeg.flags_.r#type() == kTableType {
                if count == nIndex {
                    return Some(pSeg);
                }
                count += 1;
            }
        }
    }
    None
}

// CJBig2_Context::GetHuffmanTable() in the C++ code, see FindSegmentByNumber().
fn GetHuffmanTable(
    huffman_tables_: &[OnceCell<Box<CJBig2_HuffmanTable>>],
    idx: usize,
) -> &CJBig2_HuffmanTable {
    debug_assert!(idx > 0);
    debug_assert!(idx < CJBig2_HuffmanTable::kNumHuffmanTables);
    huffman_tables_[idx].get_or_init(|| Box::new(CJBig2_HuffmanTable::new_from_index(idx)))
}

impl<'a> CJBig2_Context<'a> {
    // Creates a context for a global segment stream and parses all of its
    // segments. Returns nullptr if parsing fails. The returned context does not
    // refer to `pGlobalSpan` afterwards, so it can outlive that data and be
    // shared by all the page contexts that use the same globals.
    pub fn CreateGlobal(
        pGlobalSpan: &[u8],
        global_key: u64,
    ) -> Option<Rc<CJBig2_Context<'static>>> {
        let mut result = CJBig2_Context::new(pGlobalSpan, global_key);
        // Global streams hold dictionaries and tables, which cannot be decoded
        // incrementally, so there is no point in pausing.
        if result.DecodeSequential(/* pPause= */ None) != JBig2_Result::kSuccess {
            return None;
        }
        // Everything that later page contexts look up lives in the parsed
        // segments now. Stop referring to the input data so this context can
        // outlive it. In Rust, that makes for a context of a different type.
        // Its page, if the global stream had one, is not needed either.
        Some(Rc::new(CJBig2_Context::<'static> {
            global_context_: result.global_context_,
            stream_: CJBig2_BitStream::new(&[], global_key),
            segment_list_: result.segment_list_,
            page_info_list_: result.page_info_list_,
            page_: None,
            huffman_tables_: result.huffman_tables_,
            in_page_: result.in_page_,
            buf_specified_: result.buf_specified_,
            pause_step_: result.pause_step_,
            processing_status_: result.processing_status_,
            gb_contexts_: result.gb_contexts_,
            arith_decoder_: result.arith_decoder_,
            grd_: result.grd_,
            segment_: result.segment_,
            offset_: result.offset_,
            ri_: result.ri_,
            reject_large_regions_when_fuzzing_: result.reject_large_regions_when_fuzzing_,
        }))
    }

    // `global_context`, if any, must have been created by CreateGlobal().
    pub fn Create(
        global_context: Option<Rc<CJBig2_Context<'static>>>,
        pSrcSpan: &'a [u8],
        src_key: u64,
    ) -> Box<CJBig2_Context<'a>> {
        let mut result = Box::new(CJBig2_Context::new(pSrcSpan, src_key));
        result.global_context_ = global_context;
        result
    }

    fn new(pSrcSpan: &'a [u8], src_key: u64) -> Self {
        let mut huffman_tables_ = Vec::new();
        huffman_tables_.resize_with(CJBig2_HuffmanTable::kNumHuffmanTables, OnceCell::new);
        Self {
            global_context_: None,
            stream_: CJBig2_BitStream::new(pSrcSpan, src_key),
            segment_list_: Vec::new(),
            page_info_list_: Vec::new(),
            page_: None,
            huffman_tables_,
            in_page_: false,
            buf_specified_: false,
            pause_step_: 10,
            processing_status_: FXCODEC_STATUS::kFrameReady,
            gb_contexts_: Vec::new(),
            arith_decoder_: None,
            grd_: None,
            segment_: None,
            offset_: 0,
            ri_: JBig2RegionInfo::default(),
            reject_large_regions_when_fuzzing_: false,
        }
    }

    pub fn GetProcessingStatus(&self) -> FXCODEC_STATUS {
        self.processing_status_
    }

    pub fn RejectLargeRegionsWhenFuzzing(&mut self) {
        self.reject_large_regions_when_fuzzing_ = true;
    }

    fn DecodeSequential(&mut self, pPause: Option<&dyn PauseIndicatorIface>) -> JBig2_Result {
        if self.stream_.getByteLeft() == 0 {
            return JBig2_Result::kEndReached;
        }

        while self.stream_.getByteLeft() >= kMinSegmentSize {
            let mut nRet: JBig2_Result;
            if self.segment_.is_none() {
                let mut segment_ = Box::new(CJBig2_Segment::new());
                nRet = self.ParseSegmentHeader(&mut segment_);
                if nRet != JBig2_Result::kSuccess {
                    return nRet;
                }
                self.segment_ = Some(segment_);
                self.offset_ = self.stream_.getOffset();
            }
            // The functions that parse the segment need the rest of the context
            // too, so the segment is not part of the context while they run.
            let mut segment_ = self.segment_.take().unwrap();
            nRet = self.ParseSegmentData(&mut segment_, pPause);
            if self.processing_status_ == FXCODEC_STATUS::kDecodeToBeContinued {
                self.segment_ = Some(segment_);
                self.pause_step_ = 2;
                return JBig2_Result::kSuccess;
            }
            if nRet == JBig2_Result::kEndReached {
                return JBig2_Result::kSuccess;
            }
            if nRet != JBig2_Result::kSuccess {
                return nRet;
            }
            if segment_.data_length_ != 0xffffffff {
                let mut new_offset = FX_SAFE_UINT32::new(self.offset_);
                new_offset += segment_.data_length_;
                if !new_offset.IsValid() {
                    self.segment_ = Some(segment_);
                    return JBig2_Result::kFailure;
                }
                self.offset_ = new_offset.ValueOrDie();
                self.stream_.setOffset(self.offset_);
            } else {
                self.stream_.addOffset(4);
            }
            self.segment_list_.push(segment_);
            if self.stream_.getByteLeft() > 0 && self.page_.is_some() {
                if let Some(pPause) = pPause {
                    if pPause.NeedToPauseNow() {
                        self.processing_status_ = FXCODEC_STATUS::kDecodeToBeContinued;
                        self.pause_step_ = 2;
                        return JBig2_Result::kSuccess;
                    }
                }
            }
        }
        JBig2_Result::kSuccess
    }

    pub fn GetFirstPage(
        &mut self,
        pBuf: &'a mut [u8],
        width: i32,
        height: i32,
        stride: i32,
        pPause: Option<&dyn PauseIndicatorIface>,
    ) -> bool {
        self.pause_step_ = 0;
        self.page_ = Some(Box::new(CJBig2_ImageBase::new_with_buffer(width, height, stride, pBuf)));
        self.buf_specified_ = true;
        if let Some(pPause) = pPause {
            if pPause.NeedToPauseNow() {
                self.pause_step_ = 1;
                self.processing_status_ = FXCODEC_STATUS::kDecodeToBeContinued;
                return true;
            }
        }
        self.Continue(pPause)
    }

    pub fn Continue(&mut self, pPause: Option<&dyn PauseIndicatorIface>) -> bool {
        self.processing_status_ = FXCODEC_STATUS::kDecodeReady;
        let mut nRet = JBig2_Result::kSuccess;
        if self.pause_step_ == 5 {
            self.processing_status_ = FXCODEC_STATUS::kDecodeFinished;
            return true;
        }

        if self.pause_step_ <= 2 {
            nRet = self.DecodeSequential(pPause);
        }
        if self.processing_status_ == FXCODEC_STATUS::kDecodeToBeContinued {
            return nRet == JBig2_Result::kSuccess;
        }

        self.pause_step_ = 5;
        if !self.buf_specified_ && nRet == JBig2_Result::kSuccess {
            self.processing_status_ = FXCODEC_STATUS::kDecodeFinished;
            return true;
        }
        self.processing_status_ = if nRet == JBig2_Result::kSuccess {
            FXCODEC_STATUS::kDecodeFinished
        } else {
            FXCODEC_STATUS::kError
        };
        nRet == JBig2_Result::kSuccess
    }

    fn ParseSegmentHeader(&mut self, pSegment: &mut CJBig2_Segment) -> JBig2_Result {
        let stream_ = &mut self.stream_;
        if stream_.readInteger(&mut pSegment.number_) != 0
            || stream_.read1Byte(&mut pSegment.flags_.c) != 0
        {
            return JBig2_Result::kFailure;
        }

        let mut cTemp: u8 = stream_.getCurByte();
        if (cTemp >> 5) == 7 {
            let mut dwTemp: u32 = 0;
            if stream_.readInteger(&mut dwTemp) != 0 {
                return JBig2_Result::kFailure;
            }
            pSegment.referred_to_segment_count_ = dwTemp as i32;
            pSegment.referred_to_segment_count_ &= 0x1fffffff;
            if pSegment.referred_to_segment_count_ > kJBig2MaxReferredSegmentCount {
                return JBig2_Result::kFailure;
            }

            let number_of_bits_to_skip: i32 = 1 + pSegment.referred_to_segment_count_;
            stream_.addOffset(CeilDiv_i32(number_of_bits_to_skip, 8) as u32);
        } else {
            if stream_.read1Byte(&mut cTemp) != 0 {
                return JBig2_Result::kFailure;
            }

            pSegment.referred_to_segment_count_ = (cTemp >> 5) as i32;
        }
        let cSSize: u8 = if pSegment.number_ > 65536 {
            4
        } else if pSegment.number_ > 256 {
            2
        } else {
            1
        };
        let cPSize: u8 = if pSegment.flags_.page_association_size() != 0 { 4 } else { 1 };
        if pSegment.referred_to_segment_count_ != 0 {
            pSegment
                .referred_to_segment_numbers_
                .resize(pSegment.referred_to_segment_count_ as usize, 0);
            for i in 0..pSegment.referred_to_segment_count_ as usize {
                match cSSize {
                    1 => {
                        if stream_.read1Byte(&mut cTemp) != 0 {
                            return JBig2_Result::kFailure;
                        }

                        pSegment.referred_to_segment_numbers_[i] = cTemp as u32;
                    }
                    2 => {
                        let mut wTemp: u16 = 0;
                        if stream_.readShortInteger(&mut wTemp) != 0 {
                            return JBig2_Result::kFailure;
                        }

                        pSegment.referred_to_segment_numbers_[i] = wTemp as u32;
                    }
                    4 => {
                        let mut dwTemp: u32 = 0;
                        if stream_.readInteger(&mut dwTemp) != 0 {
                            return JBig2_Result::kFailure;
                        }

                        pSegment.referred_to_segment_numbers_[i] = dwTemp;
                    }
                    _ => {}
                }
                if pSegment.referred_to_segment_numbers_[i] >= pSegment.number_ {
                    return JBig2_Result::kFailure;
                }
            }
        }
        if cPSize == 1 {
            if stream_.read1Byte(&mut cTemp) != 0 {
                return JBig2_Result::kFailure;
            }
            pSegment.page_association_ = cTemp as u32;
        } else if stream_.readInteger(&mut pSegment.page_association_) != 0 {
            return JBig2_Result::kFailure;
        }
        if stream_.readInteger(&mut pSegment.data_length_) != 0 {
            return JBig2_Result::kFailure;
        }

        pSegment.data_offset_ = stream_.getOffset();
        pSegment.state_ = JBIG2_SEGMENT_DATA_UNPARSED;
        JBig2_Result::kSuccess
    }

    fn ParseSegmentData(
        &mut self,
        pSegment: &mut CJBig2_Segment,
        pPause: Option<&dyn PauseIndicatorIface>,
    ) -> JBig2_Result {
        let mut ret = self.ProcessingParseSegmentData(pSegment, pPause);
        while self.processing_status_ == FXCODEC_STATUS::kDecodeToBeContinued
            && self.stream_.getByteLeft() > 0
        {
            ret = self.ProcessingParseSegmentData(pSegment, pPause);
        }
        ret
    }

    fn ProcessingParseSegmentData(
        &mut self,
        pSegment: &mut CJBig2_Segment,
        pPause: Option<&dyn PauseIndicatorIface>,
    ) -> JBig2_Result {
        match pSegment.flags_.r#type() {
            0 => return self.ParseSymbolDict(pSegment),
            4 | 6 | 7 => {
                if !self.in_page_ {
                    return JBig2_Result::kFailure;
                }
                return self.ParseTextRegion(pSegment);
            }
            16 => return self.ParsePatternDict(pSegment, pPause),
            20 | 22 | 23 => {
                if !self.in_page_ {
                    return JBig2_Result::kFailure;
                }
                return self.ParseHalftoneRegion(pSegment, pPause);
            }
            36 | 38 | 39 => {
                if !self.in_page_ {
                    return JBig2_Result::kFailure;
                }
                return self.ParseGenericRegion(pSegment, pPause);
            }
            40 | 42 | 43 => {
                if !self.in_page_ {
                    return JBig2_Result::kFailure;
                }
                return self.ParseGenericRefinementRegion(pSegment);
            }
            48 => {
                let mut segment_flags: u8 = 0;
                let mut striping_info: u16 = 0;
                let mut pPageInfo = Box::new(JBig2PageInfo::default());
                if self.stream_.readInteger(&mut pPageInfo.width_) != 0
                    || self.stream_.readInteger(&mut pPageInfo.height_) != 0
                    || self.stream_.readInteger(&mut pPageInfo.resolution_x_) != 0
                    || self.stream_.readInteger(&mut pPageInfo.resolution_y_) != 0
                    || self.stream_.read1Byte(&mut segment_flags) != 0
                    || self.stream_.readShortInteger(&mut striping_info) != 0
                {
                    return JBig2_Result::kFailure;
                }

                pPageInfo.default_pixel_value_ = (segment_flags & 4) != 0;
                pPageInfo.is_striped_ = (striping_info & 0x8000) != 0;
                pPageInfo.max_stripe_size_ = striping_info & 0x7fff;
                let bMaxHeight = pPageInfo.height_ == 0xffffffff;
                if bMaxHeight && !pPageInfo.is_striped_ {
                    pPageInfo.is_striped_ = true;
                }

                if !self.buf_specified_ {
                    let height: u32 = if bMaxHeight {
                        pPageInfo.max_stripe_size_ as u32
                    } else {
                        pPageInfo.height_
                    };
                    self.page_ = Some(Box::new(CJBig2_ImageBase::new(
                        pPageInfo.width_ as i32,
                        height as i32,
                    )));
                }

                let page_ = self.page_.as_mut().unwrap();
                if !page_.has_data() {
                    self.processing_status_ = FXCODEC_STATUS::kError;
                    return JBig2_Result::kFailure;
                }

                page_.Fill(pPageInfo.default_pixel_value_);
                self.page_info_list_.push(pPageInfo);
                self.in_page_ = true;
            }
            49 => {
                self.in_page_ = false;
                return JBig2_Result::kEndReached;
            }
            50 => {
                self.stream_.addOffset(pSegment.data_length_);
            }
            51 => return JBig2_Result::kEndReached,
            52 => {
                self.stream_.addOffset(pSegment.data_length_);
            }
            53 => return self.ParseTable(pSegment),
            62 => {
                self.stream_.addOffset(pSegment.data_length_);
            }
            _ => {}
        }
        JBig2_Result::kSuccess
    }

    fn ParseSymbolDict(&mut self, pSegment: &mut CJBig2_Segment) -> JBig2_Result {
        // In the C++ code, these are member functions and the fields they use.
        let Self { global_context_, stream_, segment_list_, huffman_tables_, .. } = self;
        let (global_context_, segment_list_) = (&*global_context_, &**segment_list_);
        let huffman_tables_ = &**huffman_tables_;
        let FindSegmentByNumber =
            move |dwNumber: u32| FindSegmentByNumber(global_context_, segment_list_, dwNumber);
        let FindReferredTableSegmentByIndex = move |pSegment: &CJBig2_Segment, nIndex: i32| {
            FindReferredTableSegmentByIndex(global_context_, segment_list_, pSegment, nIndex)
        };
        let GetHuffmanTable = move |idx: usize| GetHuffmanTable(huffman_tables_, idx);

        let mut wFlags: u16 = 0;
        if stream_.readShortInteger(&mut wFlags) != 0 {
            return JBig2_Result::kFailure;
        }

        let mut pSymbolDictDecoder = Box::new(CJBig2_SDDProc::new());
        pSymbolDictDecoder.SDHUFF = (wFlags & 0x0001) != 0;
        pSymbolDictDecoder.SDREFAGG = ((wFlags >> 1) & 0x0001) != 0;
        pSymbolDictDecoder.SDTEMPLATE = ((wFlags >> 10) & 0x0003) as u8;
        pSymbolDictDecoder.SDRTEMPLATE = ((wFlags >> 12) & 0x0003) != 0;
        if !pSymbolDictDecoder.SDHUFF {
            let dwTemp: u32 = if pSymbolDictDecoder.SDTEMPLATE == 0 { 8 } else { 2 };
            for i in 0..dwTemp {
                let mut cTemp: u8 = 0;
                if stream_.read1Byte(&mut cTemp) != 0 {
                    return JBig2_Result::kFailure;
                }
                pSymbolDictDecoder.SDAT[i as usize] = cTemp as i8;
            }
        }
        if pSymbolDictDecoder.SDREFAGG && !pSymbolDictDecoder.SDRTEMPLATE {
            for i in 0..4 {
                let mut cTemp: u8 = 0;
                if stream_.read1Byte(&mut cTemp) != 0 {
                    return JBig2_Result::kFailure;
                }
                pSymbolDictDecoder.SDRAT[i] = cTemp as i8;
            }
        }
        if stream_.readInteger(&mut pSymbolDictDecoder.SDNUMEXSYMS) != 0
            || stream_.readInteger(&mut pSymbolDictDecoder.SDNUMNEWSYMS) != 0
        {
            return JBig2_Result::kFailure;
        }
        if pSymbolDictDecoder.SDNUMEXSYMS > kJBig2MaxExportSymbols
            || pSymbolDictDecoder.SDNUMNEWSYMS > kJBig2MaxNewSymbols
        {
            return JBig2_Result::kFailure;
        }
        for i in 0..pSegment.referred_to_segment_count_ {
            if FindSegmentByNumber(pSegment.referred_to_segment_numbers_[i as usize]).is_none() {
                return JBig2_Result::kFailure;
            }
        }
        let mut pLRSeg: Option<&CJBig2_Segment> = None;
        let mut dwNumSyms = FX_SAFE_UINT32::new(0);
        for i in 0..pSegment.referred_to_segment_count_ {
            let pSeg =
                FindSegmentByNumber(pSegment.referred_to_segment_numbers_[i as usize]).unwrap();
            if pSeg.flags_.r#type() == 0 {
                dwNumSyms += pSeg.symbol_dict_.as_ref().unwrap().NumImages();
                pLRSeg = Some(pSeg);
            }
        }
        pSymbolDictDecoder.SDNUMINSYMS = dwNumSyms.ValueOrDie();

        let mut SDINSYMS: Vec<Option<Rc<CJBig2_Symbol>>> =
            vec![None; pSymbolDictDecoder.SDNUMINSYMS as usize];
        if !SDINSYMS.is_empty() {
            dwNumSyms = FX_SAFE_UINT32::new(0);
            for i in 0..pSegment.referred_to_segment_count_ {
                let pSeg =
                    FindSegmentByNumber(pSegment.referred_to_segment_numbers_[i as usize]).unwrap();
                if pSeg.flags_.r#type() == 0 {
                    let dict = pSeg.symbol_dict_.as_ref().unwrap();
                    for j in 0..dict.NumImages() as u32 {
                        let dwTemp: u32 = (dwNumSyms + j).ValueOrDie();
                        SDINSYMS[dwTemp as usize] = dict.GetSymbol(j as usize).clone();
                    }
                    dwNumSyms += dict.NumImages();
                }
            }
        }
        pSymbolDictDecoder.SDINSYMS = SDINSYMS;

        let cSDHUFFDH: u8 = ((wFlags >> 2) & 0x0003) as u8;
        let cSDHUFFDW: u8 = ((wFlags >> 4) & 0x0003) as u8;
        if pSymbolDictDecoder.SDHUFF {
            if cSDHUFFDH == 2 || cSDHUFFDW == 2 {
                return JBig2_Result::kFailure;
            }

            let mut nIndex: i32 = 0;
            if cSDHUFFDH == 0 {
                pSymbolDictDecoder.SDHUFFDH = Some(GetHuffmanTable(4));
            } else if cSDHUFFDH == 1 {
                pSymbolDictDecoder.SDHUFFDH = Some(GetHuffmanTable(5));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pSymbolDictDecoder.SDHUFFDH = pSeg.huffman_table_.as_deref();
            }
            if cSDHUFFDW == 0 {
                pSymbolDictDecoder.SDHUFFDW = Some(GetHuffmanTable(2));
            } else if cSDHUFFDW == 1 {
                pSymbolDictDecoder.SDHUFFDW = Some(GetHuffmanTable(3));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pSymbolDictDecoder.SDHUFFDW = pSeg.huffman_table_.as_deref();
            }
            let cSDHUFFBMSIZE: u8 = ((wFlags >> 6) & 0x0001) as u8;
            if cSDHUFFBMSIZE == 0 {
                pSymbolDictDecoder.SDHUFFBMSIZE = Some(GetHuffmanTable(1));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pSymbolDictDecoder.SDHUFFBMSIZE = pSeg.huffman_table_.as_deref();
            }
            if pSymbolDictDecoder.SDREFAGG {
                let cSDHUFFAGGINST: u8 = ((wFlags >> 7) & 0x0001) as u8;
                if cSDHUFFAGGINST == 0 {
                    pSymbolDictDecoder.SDHUFFAGGINST = Some(GetHuffmanTable(1));
                } else {
                    let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                        return JBig2_Result::kFailure;
                    };
                    pSymbolDictDecoder.SDHUFFAGGINST = pSeg.huffman_table_.as_deref();
                }
            }
        }

        let bUseGbContext: bool = !pSymbolDictDecoder.SDHUFF;
        let bUseGrContext: bool = pSymbolDictDecoder.SDREFAGG;
        let gbContextSize: usize = GetHuffContextSize(pSymbolDictDecoder.SDTEMPLATE);
        let grContextSize: usize = GetRefAggContextSize(pSymbolDictDecoder.SDRTEMPLATE);
        let mut gbContexts: Vec<JBig2ArithCtx> = Vec::new();
        let mut grContexts: Vec<JBig2ArithCtx> = Vec::new();
        if (wFlags & 0x0100) != 0 && pLRSeg.is_some() {
            let pLRSeg = pLRSeg.unwrap();
            if bUseGbContext {
                gbContexts = pLRSeg.symbol_dict_.as_ref().unwrap().GbContexts().clone();
                if gbContexts.len() != gbContextSize {
                    return JBig2_Result::kFailure;
                }
            }
            if bUseGrContext {
                grContexts = pLRSeg.symbol_dict_.as_ref().unwrap().GrContexts().clone();
                if grContexts.len() != grContextSize {
                    return JBig2_Result::kFailure;
                }
            }
        } else {
            if bUseGbContext {
                gbContexts.resize(gbContextSize, JBig2ArithCtx::default());
            }
            if bUseGrContext {
                grContexts.resize(grContextSize, JBig2ArithCtx::default());
            }
        }

        pSegment.result_type_ = JBIG2_SYMBOL_DICT_POINTER;
        if bUseGbContext {
            let mut pArithDecoder = CJBig2_ArithDecoder::new(stream_);
            pSegment.symbol_dict_ = pSymbolDictDecoder.DecodeArith(
                &mut pArithDecoder,
                &mut gbContexts,
                &mut grContexts,
            );
            if pSegment.symbol_dict_.is_none() {
                return JBig2_Result::kFailure;
            }

            stream_.alignByte();
            stream_.addOffset(2);
        } else {
            pSegment.symbol_dict_ =
                pSymbolDictDecoder.DecodeHuffman(stream_, &mut gbContexts, &mut grContexts);
            if pSegment.symbol_dict_.is_none() {
                return JBig2_Result::kFailure;
            }
            stream_.alignByte();
        }
        if (wFlags & 0x0200) != 0 {
            if bUseGbContext {
                pSegment.symbol_dict_.as_mut().unwrap().SetGbContexts(gbContexts);
            }
            if bUseGrContext {
                pSegment.symbol_dict_.as_mut().unwrap().SetGrContexts(grContexts);
            }
        }
        JBig2_Result::kSuccess
    }

    fn ParseTextRegion(&mut self, pSegment: &mut CJBig2_Segment) -> JBig2_Result {
        let mut wFlags: u16 = 0;
        let mut ri = JBig2RegionInfo::default();
        if self.ParseRegionInfo(&mut ri) != JBig2_Result::kSuccess
            || self.stream_.readShortInteger(&mut wFlags) != 0
        {
            return JBig2_Result::kFailure;
        }
        if !CJBig2_Image::IsValidImageSize(ri.width, ri.height) {
            return JBig2_Result::kFailure;
        }

        // In the C++ code, these are member functions and the fields they use.
        let Self {
            global_context_,
            stream_,
            segment_list_,
            huffman_tables_,
            page_,
            page_info_list_,
            buf_specified_,
            ..
        } = self;
        let (global_context_, segment_list_) = (&*global_context_, &**segment_list_);
        let huffman_tables_ = &**huffman_tables_;
        let FindSegmentByNumber =
            move |dwNumber: u32| FindSegmentByNumber(global_context_, segment_list_, dwNumber);
        let FindReferredTableSegmentByIndex = move |pSegment: &CJBig2_Segment, nIndex: i32| {
            FindReferredTableSegmentByIndex(global_context_, segment_list_, pSegment, nIndex)
        };
        let GetHuffmanTable = move |idx: usize| GetHuffmanTable(huffman_tables_, idx);

        let mut pTRD = Box::new(CJBig2_TRDProc::new());
        pTRD.SBW = ri.width as u32;
        pTRD.SBH = ri.height as u32;
        pTRD.SBHUFF = (wFlags & 0x0001) != 0;
        pTRD.SBREFINE = ((wFlags >> 1) & 0x0001) != 0;
        let dwTemp: u32 = ((wFlags >> 2) & 0x0003) as u32;
        pTRD.SBSTRIPS = 1 << dwTemp;
        pTRD.REFCORNER = JBig2Corner::from_u8(((wFlags >> 4) & 0x0003) as u8);
        pTRD.TRANSPOSED = ((wFlags >> 6) & 0x0001) != 0;
        pTRD.SBCOMBOP = JBig2ComposeOp::from_u8(((wFlags >> 7) & 0x0003) as u8);
        pTRD.SBDEFPIXEL = ((wFlags >> 9) & 0x0001) != 0;
        pTRD.SBDSOFFSET = ((wFlags >> 10) & 0x001f) as i8;
        if pTRD.SBDSOFFSET >= 0x0010 {
            pTRD.SBDSOFFSET -= 0x0020;
        }
        pTRD.SBRTEMPLATE = ((wFlags >> 15) & 0x0001) != 0;

        if pTRD.SBHUFF && stream_.readShortInteger(&mut wFlags) != 0 {
            return JBig2_Result::kFailure;
        }
        if pTRD.SBREFINE && !pTRD.SBRTEMPLATE {
            for i in 0..4 {
                let mut cTemp: u8 = 0;
                if stream_.read1Byte(&mut cTemp) != 0 {
                    return JBig2_Result::kFailure;
                }
                pTRD.SBRAT[i] = cTemp as i8;
            }
        }
        if stream_.readInteger(&mut pTRD.SBNUMINSTANCES) != 0 {
            return JBig2_Result::kFailure;
        }

        // Assume each instance takes at least 0.25 bits when encoded. That
        // means for a stream of length N bytes, there can be at most 32N
        // instances. This is a conservative estimate just to sanitize the
        // |SBNUMINSTANCES| value. Use FX_SAFE_INT32 to be safe, though it
        // should never overflow because PDFs have a maximum size of roughly 11
        // GB.
        let mut nMaxStripInstances = FX_SAFE_INT32::new(stream_.getBufSpan().len());
        nMaxStripInstances *= 32;
        if pTRD.SBNUMINSTANCES > nMaxStripInstances.ValueOrDie() as u32 {
            return JBig2_Result::kFailure;
        }

        for i in 0..pSegment.referred_to_segment_count_ {
            if FindSegmentByNumber(pSegment.referred_to_segment_numbers_[i as usize]).is_none() {
                return JBig2_Result::kFailure;
            }
        }

        let mut dwNumSyms = FX_SAFE_UINT32::new(0);
        for i in 0..pSegment.referred_to_segment_count_ {
            let pSeg =
                FindSegmentByNumber(pSegment.referred_to_segment_numbers_[i as usize]).unwrap();
            if pSeg.flags_.r#type() == 0 {
                dwNumSyms += pSeg.symbol_dict_.as_ref().unwrap().NumImages();
            }
        }
        pTRD.SBNUMSYMS = dwNumSyms.ValueOrDie();

        let mut SBSYMS: Vec<Option<&CJBig2_Image>> = vec![None; pTRD.SBNUMSYMS as usize];
        if !SBSYMS.is_empty() {
            dwNumSyms = FX_SAFE_UINT32::new(0);
            for i in 0..pSegment.referred_to_segment_count_ {
                let pSeg =
                    FindSegmentByNumber(pSegment.referred_to_segment_numbers_[i as usize]).unwrap();
                if pSeg.flags_.r#type() == 0 {
                    let dict = pSeg.symbol_dict_.as_ref().unwrap();
                    for j in 0..dict.NumImages() as u32 {
                        let dwIndex: u32 = (dwNumSyms + j).ValueOrDie();
                        SBSYMS[dwIndex as usize] = dict.GetImage(j as usize);
                    }
                    dwNumSyms += dict.NumImages();
                }
            }
        }
        pTRD.SBSYMS = SBSYMS;

        let mut SBSYMCODELEN: u8 = 0;
        if pTRD.SBHUFF {
            let SBSYMCODES: CJBig2_HuffmanTable =
                Self::DecodeSymbolIDHuffmanTable(stream_, pTRD.SBNUMSYMS);
            if !SBSYMCODES.IsOK() {
                return JBig2_Result::kFailure;
            }

            stream_.alignByte();
            pTRD.SBSYMCODES = SBSYMCODES;
        } else {
            SBSYMCODELEN = CeilLog2(pTRD.SBNUMSYMS);
        }

        if pTRD.SBHUFF {
            let cSBHUFFFS: u8 = (wFlags & 0x0003) as u8;
            let cSBHUFFDS: u8 = ((wFlags >> 2) & 0x0003) as u8;
            let cSBHUFFDT: u8 = ((wFlags >> 4) & 0x0003) as u8;
            let cSBHUFFRDW: u8 = ((wFlags >> 6) & 0x0003) as u8;
            let cSBHUFFRDH: u8 = ((wFlags >> 8) & 0x0003) as u8;
            let cSBHUFFRDX: u8 = ((wFlags >> 10) & 0x0003) as u8;
            let cSBHUFFRDY: u8 = ((wFlags >> 12) & 0x0003) as u8;
            let cSBHUFFRSIZE: u8 = ((wFlags >> 14) & 0x0001) as u8;
            if cSBHUFFFS == 2
                || cSBHUFFRDW == 2
                || cSBHUFFRDH == 2
                || cSBHUFFRDX == 2
                || cSBHUFFRDY == 2
            {
                return JBig2_Result::kFailure;
            }
            let mut nIndex: i32 = 0;
            if cSBHUFFFS == 0 {
                pTRD.SBHUFFFS = Some(GetHuffmanTable(6));
            } else if cSBHUFFFS == 1 {
                pTRD.SBHUFFFS = Some(GetHuffmanTable(7));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pTRD.SBHUFFFS = pSeg.huffman_table_.as_deref();
            }
            if cSBHUFFDS == 0 {
                pTRD.SBHUFFDS = Some(GetHuffmanTable(8));
            } else if cSBHUFFDS == 1 {
                pTRD.SBHUFFDS = Some(GetHuffmanTable(9));
            } else if cSBHUFFDS == 2 {
                pTRD.SBHUFFDS = Some(GetHuffmanTable(10));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pTRD.SBHUFFDS = pSeg.huffman_table_.as_deref();
            }
            if cSBHUFFDT == 0 {
                pTRD.SBHUFFDT = Some(GetHuffmanTable(11));
            } else if cSBHUFFDT == 1 {
                pTRD.SBHUFFDT = Some(GetHuffmanTable(12));
            } else if cSBHUFFDT == 2 {
                pTRD.SBHUFFDT = Some(GetHuffmanTable(13));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pTRD.SBHUFFDT = pSeg.huffman_table_.as_deref();
            }
            if cSBHUFFRDW == 0 {
                pTRD.SBHUFFRDW = Some(GetHuffmanTable(14));
            } else if cSBHUFFRDW == 1 {
                pTRD.SBHUFFRDW = Some(GetHuffmanTable(15));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pTRD.SBHUFFRDW = pSeg.huffman_table_.as_deref();
            }
            if cSBHUFFRDH == 0 {
                pTRD.SBHUFFRDH = Some(GetHuffmanTable(14));
            } else if cSBHUFFRDH == 1 {
                pTRD.SBHUFFRDH = Some(GetHuffmanTable(15));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pTRD.SBHUFFRDH = pSeg.huffman_table_.as_deref();
            }
            if cSBHUFFRDX == 0 {
                pTRD.SBHUFFRDX = Some(GetHuffmanTable(14));
            } else if cSBHUFFRDX == 1 {
                pTRD.SBHUFFRDX = Some(GetHuffmanTable(15));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pTRD.SBHUFFRDX = pSeg.huffman_table_.as_deref();
            }
            if cSBHUFFRDY == 0 {
                pTRD.SBHUFFRDY = Some(GetHuffmanTable(14));
            } else if cSBHUFFRDY == 1 {
                pTRD.SBHUFFRDY = Some(GetHuffmanTable(15));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                nIndex += 1;
                pTRD.SBHUFFRDY = pSeg.huffman_table_.as_deref();
            }
            if cSBHUFFRSIZE == 0 {
                pTRD.SBHUFFRSIZE = Some(GetHuffmanTable(1));
            } else {
                let Some(pSeg) = FindReferredTableSegmentByIndex(pSegment, nIndex) else {
                    return JBig2_Result::kFailure;
                };
                pTRD.SBHUFFRSIZE = pSeg.huffman_table_.as_deref();
            }
        }
        let mut grContexts: Vec<JBig2ArithCtx> = Vec::new();
        if pTRD.SBREFINE {
            let size: usize = GetRefAggContextSize(pTRD.SBRTEMPLATE);
            grContexts = vec![JBig2ArithCtx::default(); size];
        }
        pSegment.result_type_ = JBIG2_IMAGE_POINTER;
        if pTRD.SBHUFF {
            pSegment.image_ = pTRD.DecodeHuffman(stream_, &mut grContexts);
            if pSegment.image_.is_none() {
                return JBig2_Result::kFailure;
            }
            stream_.alignByte();
        } else {
            let mut pArithDecoder = CJBig2_ArithDecoder::new(stream_);
            let mut ids = JBig2IntDecoderState::new(SBSYMCODELEN);
            pSegment.image_ = pTRD.DecodeArith(&mut pArithDecoder, &mut grContexts, &mut ids);
            if pSegment.image_.is_none() {
                return JBig2_Result::kFailure;
            }
            stream_.alignByte();
            stream_.addOffset(2);
        }
        if pSegment.flags_.r#type() != 4 {
            let page_ = page_.as_mut().unwrap();
            if !*buf_specified_ {
                let pPageInfo = page_info_list_.last().unwrap();
                if pPageInfo.is_striped_ && ri.y.wrapping_add(ri.height) > page_.height() {
                    page_.Expand(ri.y.wrapping_add(ri.height), pPageInfo.default_pixel_value_);
                }
            }
            page_.ComposeFrom(
                ri.x as i64,
                ri.y as i64,
                pSegment.image_.as_deref().unwrap(),
                GetComposeOp(ri.flags),
            );
            pSegment.image_ = None;
        }
        JBig2_Result::kSuccess
    }

    fn ParsePatternDict(
        &mut self,
        pSegment: &mut CJBig2_Segment,
        pPause: Option<&dyn PauseIndicatorIface>,
    ) -> JBig2_Result {
        let stream_ = &mut self.stream_;
        let mut cFlags: u8 = 0;
        let mut pPDD = Box::new(CJBig2_PDDProc::new());
        if stream_.read1Byte(&mut cFlags) != 0
            || stream_.read1Byte(&mut pPDD.HDPW) != 0
            || stream_.read1Byte(&mut pPDD.HDPH) != 0
            || stream_.readInteger(&mut pPDD.GRAYMAX) != 0
        {
            return JBig2_Result::kFailure;
        }
        if pPDD.GRAYMAX > kJBig2MaxPatternIndex {
            return JBig2_Result::kFailure;
        }

        pPDD.HDMMR = (cFlags & 0x01) != 0;
        pPDD.HDTEMPLATE = (cFlags >> 1) & 0x03;
        pSegment.result_type_ = JBIG2_PATTERN_DICT_POINTER;
        if pPDD.HDMMR {
            pSegment.pattern_dict_ = pPDD.DecodeMMR(stream_);
            if pSegment.pattern_dict_.is_none() {
                return JBig2_Result::kFailure;
            }
            stream_.alignByte();
        } else {
            let size: usize = GetHuffContextSize(pPDD.HDTEMPLATE);
            let mut gbContexts = vec![JBig2ArithCtx::default(); size];
            let mut pArithDecoder = CJBig2_ArithDecoder::new(stream_);
            pSegment.pattern_dict_ = pPDD.DecodeArith(&mut pArithDecoder, &mut gbContexts, pPause);
            if pSegment.pattern_dict_.is_none() {
                return JBig2_Result::kFailure;
            }

            stream_.alignByte();
            stream_.addOffset(2);
        }
        JBig2_Result::kSuccess
    }

    fn ParseHalftoneRegion(
        &mut self,
        pSegment: &mut CJBig2_Segment,
        pPause: Option<&dyn PauseIndicatorIface>,
    ) -> JBig2_Result {
        let mut cFlags: u8 = 0;
        let mut ri = JBig2RegionInfo::default();
        let mut pHRD = Box::new(CJBig2_HTRDProc::new());
        let mut dwHGX: u32 = 0;
        let mut dwHGY: u32 = 0;
        if self.ParseRegionInfo(&mut ri) != JBig2_Result::kSuccess
            || self.stream_.read1Byte(&mut cFlags) != 0
            || self.stream_.readInteger(&mut pHRD.HGW) != 0
            || self.stream_.readInteger(&mut pHRD.HGH) != 0
            || self.stream_.readInteger(&mut dwHGX) != 0
            || self.stream_.readInteger(&mut dwHGY) != 0
            || self.stream_.readShortInteger(&mut pHRD.HRX) != 0
            || self.stream_.readShortInteger(&mut pHRD.HRY) != 0
        {
            return JBig2_Result::kFailure;
        }
        pHRD.HGX = dwHGX as i32;
        pHRD.HGY = dwHGY as i32;

        if !CJBig2_Image::IsValidImageSize(pHRD.HGW as i32, pHRD.HGH as i32) {
            return JBig2_Result::kFailure;
        }

        if !CJBig2_Image::IsValidImageSize(ri.width, ri.height) {
            return JBig2_Result::kFailure;
        }

        // In the C++ code, these are member functions and the fields they use.
        let Self {
            global_context_,
            stream_,
            segment_list_,
            page_,
            page_info_list_,
            buf_specified_,
            ..
        } = self;
        let (global_context_, segment_list_) = (&*global_context_, &**segment_list_);
        let FindSegmentByNumber =
            move |dwNumber: u32| FindSegmentByNumber(global_context_, segment_list_, dwNumber);

        pHRD.HBW = ri.width as u32;
        pHRD.HBH = ri.height as u32;
        pHRD.HMMR = (cFlags & 0x01) != 0;
        pHRD.HTEMPLATE = (cFlags >> 1) & 0x03;
        pHRD.HENABLESKIP = ((cFlags >> 3) & 0x01) != 0;
        pHRD.HCOMBOP = GetComposeOp(cFlags >> 4);
        pHRD.HDEFPIXEL = ((cFlags >> 7) & 0x01) != 0;
        if pSegment.referred_to_segment_count_ != 1 {
            return JBig2_Result::kFailure;
        }

        let pSeg = FindSegmentByNumber(pSegment.referred_to_segment_numbers_[0]);
        let Some(pSeg) = pSeg else {
            return JBig2_Result::kFailure;
        };
        if pSeg.flags_.r#type() != 16 {
            return JBig2_Result::kFailure;
        }

        let pPatternDict = pSeg.pattern_dict_.as_deref();
        let Some(pPatternDict) = pPatternDict else {
            return JBig2_Result::kFailure;
        };
        if pPatternDict.NUMPATS == 0 {
            return JBig2_Result::kFailure;
        }

        pHRD.HNUMPATS = pPatternDict.NUMPATS;
        pHRD.HPATS = Some(&pPatternDict.HDPATS);
        pHRD.HPW = pPatternDict.HDPATS[0].as_ref().unwrap().width() as u8;
        pHRD.HPH = pPatternDict.HDPATS[0].as_ref().unwrap().height() as u8;
        pSegment.result_type_ = JBIG2_IMAGE_POINTER;
        if pHRD.HMMR {
            pSegment.image_ = pHRD.DecodeMMR(stream_);
            if pSegment.image_.is_none() {
                return JBig2_Result::kFailure;
            }
            stream_.alignByte();
        } else {
            let size: usize = GetHuffContextSize(pHRD.HTEMPLATE);
            let mut gbContexts = vec![JBig2ArithCtx::default(); size];
            let mut pArithDecoder = CJBig2_ArithDecoder::new(stream_);
            pSegment.image_ = pHRD.DecodeArith(&mut pArithDecoder, &mut gbContexts, pPause);
            if pSegment.image_.is_none() {
                return JBig2_Result::kFailure;
            }

            stream_.alignByte();
            stream_.addOffset(2);
        }
        if pSegment.flags_.r#type() != 20 {
            let page_ = page_.as_mut().unwrap();
            if !*buf_specified_ {
                let pPageInfo = page_info_list_.last().unwrap();
                if pPageInfo.is_striped_ && ri.y.wrapping_add(ri.height) > page_.height() {
                    page_.Expand(ri.y.wrapping_add(ri.height), pPageInfo.default_pixel_value_);
                }
            }
            page_.ComposeFrom(
                ri.x as i64,
                ri.y as i64,
                pSegment.image_.as_deref().unwrap(),
                GetComposeOp(ri.flags),
            );
            pSegment.image_ = None;
        }
        JBig2_Result::kSuccess
    }

    fn ParseGenericRegion(
        &mut self,
        pSegment: &mut CJBig2_Segment,
        pPause: Option<&dyn PauseIndicatorIface>,
    ) -> JBig2_Result {
        if self.grd_.is_none() {
            let mut pGRD = Box::new(CJBig2_GRDProc::new());
            let mut cFlags: u8 = 0;
            let mut ri_ = self.ri_;
            let nRet = self.ParseRegionInfo(&mut ri_);
            self.ri_ = ri_;
            if nRet != JBig2_Result::kSuccess || self.stream_.read1Byte(&mut cFlags) != 0 {
                return JBig2_Result::kFailure;
            }
            if self.ri_.height < 0 || self.ri_.width < 0 {
                return JBig2_Result::kFailure;
            }
            pGRD.GBW = self.ri_.width as u32;
            pGRD.GBH = self.ri_.height as u32;
            pGRD.MMR = (cFlags & 0x01) != 0;
            pGRD.GBTEMPLATE = (cFlags >> 1) & 0x03;
            pGRD.TPGDON = ((cFlags >> 3) & 0x01) != 0;
            if !pGRD.MMR {
                if pGRD.GBTEMPLATE == 0 {
                    for i in 0..8 {
                        let mut cTemp: u8 = 0;
                        if self.stream_.read1Byte(&mut cTemp) != 0 {
                            return JBig2_Result::kFailure;
                        }
                        pGRD.GBAT[i] = cTemp as i8;
                    }
                } else {
                    for i in 0..2 {
                        let mut cTemp: u8 = 0;
                        if self.stream_.read1Byte(&mut cTemp) != 0 {
                            return JBig2_Result::kFailure;
                        }
                        pGRD.GBAT[i] = cTemp as i8;
                    }
                }
            }
            pGRD.USESKIP = false;
            self.grd_ = Some(pGRD);
        }
        let Self {
            stream_,
            page_,
            page_info_list_,
            buf_specified_,
            processing_status_,
            gb_contexts_,
            arith_decoder_,
            grd_,
            ri_,
            ..
        } = self;
        let grd = grd_.as_mut().unwrap();
        pSegment.result_type_ = JBIG2_IMAGE_POINTER;
        if grd.MMR {
            grd.StartDecodeMMR(&mut pSegment.image_, stream_);
            if pSegment.image_.is_none() {
                *grd_ = None;
                return JBig2_Result::kFailure;
            }
            stream_.alignByte();
        } else {
            if gb_contexts_.is_empty() {
                gb_contexts_.resize(GetHuffContextSize(grd.GBTEMPLATE), JBig2ArithCtx::default());
            }

            let bStart: bool = arith_decoder_.is_none();
            // The C++ code's `arith_decoder_` lives here while this function
            // runs, see CJBig2_ArithDecoderState.
            let mut arith_decoder = match arith_decoder_.take() {
                None => CJBig2_ArithDecoder::new(stream_),
                Some(state) => CJBig2_ArithDecoder::Attach(state, stream_),
            };
            {
                // |state.gbContexts| can't exist when gb_contexts_.clear() called below.
                let mut state = ProgressiveArithDecodeState {
                    pImage: &mut pSegment.image_,
                    pArithDecoder: &mut arith_decoder,
                    gbContexts: gb_contexts_,
                    pPause,
                };
                *processing_status_ = if bStart {
                    grd.StartDecodeArith(&mut state)
                } else {
                    grd.ContinueDecode(&mut state)
                };
                if *processing_status_ == FXCODEC_STATUS::kDecodeToBeContinued {
                    *arith_decoder_ = Some(arith_decoder.Detach());
                    if pSegment.flags_.r#type() != 36 {
                        let page_ = page_.as_mut().unwrap();
                        if !*buf_specified_ {
                            let pPageInfo = page_info_list_.last().unwrap();
                            if pPageInfo.is_striped_
                                && ri_.y.wrapping_add(ri_.height) > page_.height()
                            {
                                page_.Expand(
                                    ri_.y.wrapping_add(ri_.height),
                                    pPageInfo.default_pixel_value_,
                                );
                            }
                        }
                        let rect = *grd.GetReplaceRect();
                        page_.ComposeFromWithRect(
                            ri_.x.wrapping_add(rect.left) as i64,
                            ri_.y.wrapping_add(rect.top) as i64,
                            pSegment.image_.as_deref().unwrap(),
                            &rect,
                            GetComposeOp(ri_.flags),
                        );
                    }
                    return JBig2_Result::kSuccess;
                }
            }
            grd.FinishDecode();
            // The C++ code's `arith_decoder_.reset()`: `arith_decoder` is not
            // used after this.
            gb_contexts_.clear();
            if pSegment.image_.is_none() {
                *processing_status_ = FXCODEC_STATUS::kError;
                *grd_ = None;
                return JBig2_Result::kFailure;
            }
            stream_.alignByte();
            stream_.addOffset(2);
        }
        if pSegment.flags_.r#type() != 36 {
            let page_ = page_.as_mut().unwrap();
            if !*buf_specified_ {
                let pPageInfo = page_info_list_.last().unwrap();
                if pPageInfo.is_striped_ && ri_.y.wrapping_add(ri_.height) > page_.height() {
                    page_.Expand(ri_.y.wrapping_add(ri_.height), pPageInfo.default_pixel_value_);
                }
            }
            let rect = *grd.GetReplaceRect();
            page_.ComposeFromWithRect(
                ri_.x.wrapping_add(rect.left) as i64,
                ri_.y.wrapping_add(rect.top) as i64,
                pSegment.image_.as_deref().unwrap(),
                &rect,
                GetComposeOp(ri_.flags),
            );
            pSegment.image_ = None;
        }
        *grd_ = None;
        JBig2_Result::kSuccess
    }

    fn ParseGenericRefinementRegion(&mut self, pSegment: &mut CJBig2_Segment) -> JBig2_Result {
        let mut ri = JBig2RegionInfo::default();
        let mut cFlags: u8 = 0;
        if self.ParseRegionInfo(&mut ri) != JBig2_Result::kSuccess
            || self.stream_.read1Byte(&mut cFlags) != 0
        {
            return JBig2_Result::kFailure;
        }
        if !CJBig2_Image::IsValidImageSize(ri.width, ri.height) {
            return JBig2_Result::kFailure;
        }

        // In the C++ code, these are member functions and the fields they use.
        let Self {
            global_context_,
            stream_,
            segment_list_,
            page_,
            page_info_list_,
            buf_specified_,
            ..
        } = self;
        let (global_context_, segment_list_) = (&*global_context_, &**segment_list_);
        let FindSegmentByNumber =
            move |dwNumber: u32| FindSegmentByNumber(global_context_, segment_list_, dwNumber);

        let page_subimage: Box<CJBig2_Image>;
        let mut pGRRD = Box::new(CJBig2_GRRDProc::new());
        pGRRD.GRW = ri.width as u32;
        pGRRD.GRH = ri.height as u32;
        pGRRD.GRTEMPLATE = (cFlags & 0x01) != 0;
        pGRRD.TPGRON = ((cFlags >> 1) & 0x01) != 0;
        if !pGRRD.GRTEMPLATE {
            for i in 0..4 {
                let mut cTemp: u8 = 0;
                if stream_.read1Byte(&mut cTemp) != 0 {
                    return JBig2_Result::kFailure;
                }
                pGRRD.GRAT[i] = cTemp as i8;
            }
        }
        let mut pSeg: Option<&CJBig2_Segment> = None;
        if pSegment.referred_to_segment_count_ > 0 {
            let mut i: i32 = 0;
            while i < pSegment.referred_to_segment_count_ {
                pSeg = FindSegmentByNumber(pSegment.referred_to_segment_numbers_[0]);
                let Some(pSeg) = pSeg else {
                    return JBig2_Result::kFailure;
                };

                if pSeg.flags_.r#type() == 4
                    || pSeg.flags_.r#type() == 20
                    || pSeg.flags_.r#type() == 36
                    || pSeg.flags_.r#type() == 40
                {
                    break;
                }
                i += 1;
            }
            if i >= pSegment.referred_to_segment_count_ {
                return JBig2_Result::kFailure;
            }

            pGRRD.GRREFERENCE = pSeg.unwrap().image_.as_deref();
        } else {
            page_subimage = page_.as_ref().unwrap().SubImage(ri.x, ri.y, ri.width, ri.height);
            pGRRD.GRREFERENCE = Some(&*page_subimage);
        }
        pGRRD.GRREFERENCEDX = 0;
        pGRRD.GRREFERENCEDY = 0;
        let size: usize = GetRefAggContextSize(pGRRD.GRTEMPLATE);
        let mut grContexts = vec![JBig2ArithCtx::default(); size];
        let mut pArithDecoder = CJBig2_ArithDecoder::new(stream_);
        pSegment.result_type_ = JBIG2_IMAGE_POINTER;
        pSegment.image_ = pGRRD.Decode(&mut pArithDecoder, &mut grContexts);
        if pSegment.image_.is_none() {
            return JBig2_Result::kFailure;
        }

        stream_.alignByte();
        stream_.addOffset(2);
        if pSegment.flags_.r#type() != 40 {
            let page_ = page_.as_mut().unwrap();
            if !*buf_specified_ {
                let pPageInfo = page_info_list_.last().unwrap();
                if pPageInfo.is_striped_ && ri.y.wrapping_add(ri.height) > page_.height() {
                    page_.Expand(ri.y.wrapping_add(ri.height), pPageInfo.default_pixel_value_);
                }
            }
            page_.ComposeFrom(
                ri.x as i64,
                ri.y as i64,
                pSegment.image_.as_deref().unwrap(),
                GetComposeOp(ri.flags),
            );
            pSegment.image_ = None;
        }
        JBig2_Result::kSuccess
    }

    fn ParseTable(&mut self, pSegment: &mut CJBig2_Segment) -> JBig2_Result {
        pSegment.result_type_ = JBIG2_HUFFMAN_TABLE_POINTER;
        pSegment.huffman_table_ = None;
        let pHuff = Box::new(CJBig2_HuffmanTable::new_from_stream(&mut self.stream_));
        if !pHuff.IsOK() {
            return JBig2_Result::kFailure;
        }

        pSegment.huffman_table_ = Some(pHuff);
        self.stream_.alignByte();
        JBig2_Result::kSuccess
    }

    fn ParseRegionInfo(&mut self, pRI: &mut JBig2RegionInfo) -> JBig2_Result {
        let stream_ = &mut self.stream_;
        let mut dwTemp: u32 = 0;
        if stream_.readInteger(&mut dwTemp) != 0 {
            return JBig2_Result::kFailure;
        }
        pRI.width = dwTemp as i32;
        if stream_.readInteger(&mut dwTemp) != 0 {
            return JBig2_Result::kFailure;
        }
        pRI.height = dwTemp as i32;
        if stream_.readInteger(&mut dwTemp) != 0 {
            return JBig2_Result::kFailure;
        }
        pRI.x = dwTemp as i32;
        if stream_.readInteger(&mut dwTemp) != 0 {
            return JBig2_Result::kFailure;
        }
        pRI.y = dwTemp as i32;
        if stream_.read1Byte(&mut pRI.flags) != 0 {
            return JBig2_Result::kFailure;
        }

        if self.reject_large_regions_when_fuzzing_ && (pRI.width > 4096 || pRI.height > 4096) {
            return JBig2_Result::kFailure;
        }

        JBig2_Result::kSuccess
    }

    fn DecodeSymbolIDHuffmanTable(
        stream_: &mut CJBig2_BitStream,
        SBNUMSYMS: u32,
    ) -> CJBig2_HuffmanTable {
        let mut runcode_lengths = [0u8; 35];
        for runcode_length in runcode_lengths.iter_mut() {
            let mut code_length: u32 = 0;
            if stream_.readNBits(4, &mut code_length) != 0 {
                return CJBig2_HuffmanTable::default();
            }
            *runcode_length = code_length as u8;
        }

        let runcode_table = CJBig2_HuffmanTable::new_from_prefix_lengths(&runcode_lengths);
        if !runcode_table.IsOK() {
            return CJBig2_HuffmanTable::default();
        }

        let runcode_decoder = CJBig2_HuffmanDecoder::new();

        let mut SBSYMCODES: Vec<u8> = vec![0; SBNUMSYMS as usize];
        let mut run: i32 = 0;
        let mut i: i32 = 0;
        while i < SBNUMSYMS as i32 {
            let mut runcode: i32 = 0;
            if runcode_decoder.DecodeAValue(stream_, &runcode_table, &mut runcode) != 0 {
                return CJBig2_HuffmanTable::default();
            }
            let mut temp: u32 = 0;
            if runcode < 32 {
                SBSYMCODES[i as usize] = runcode as u8;
                run = 0;
            } else if runcode == 32 {
                if stream_.readNBits(2, &mut temp) != 0 {
                    return CJBig2_HuffmanTable::default();
                }
                run = (temp + 3) as i32;
            } else if runcode == 33 {
                if stream_.readNBits(3, &mut temp) != 0 {
                    return CJBig2_HuffmanTable::default();
                }
                run = (temp + 3) as i32;
            } else if runcode == 34 {
                if stream_.readNBits(7, &mut temp) != 0 {
                    return CJBig2_HuffmanTable::default();
                }
                run = (temp + 11) as i32;
            }
            if run > 0 {
                if i + run > SBNUMSYMS as i32 {
                    return CJBig2_HuffmanTable::default();
                }
                for k in 0..run {
                    if runcode == 32 && i > 0 {
                        SBSYMCODES[(i + k) as usize] = SBSYMCODES[(i - 1) as usize];
                    } else {
                        SBSYMCODES[(i + k) as usize] = 0;
                    }
                }
                i += run;
            } else {
                i += 1;
            }
        }
        CJBig2_HuffmanTable::new_from_prefix_lengths(&SBSYMCODES)
    }
}
