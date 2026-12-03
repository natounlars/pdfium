// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::{PauseIndicatorIface, FXCODEC_STATUS, FX_RECT};
use crate::jbig2_arith_decoder::{CJBig2_ArithDecoder, JBig2ArithCtx};
use crate::jbig2_bit_stream::CJBig2_BitStream;
use crate::jbig2_decoder::FaxModule;
use crate::jbig2_image::{CJBig2_Image, JBig2Line};

// The generic region templates (6.2.5.3), for the optimized decoders that
// handle the nominal AT pixel positions.
struct TemplateTraits<const kTemplate: i32>;

trait TemplateTraitsT {
    // The context in which SLTP is decoded (6.2.5.7).
    const kTpContext: u32;
    const kContextMask: u32;
    const kRow1Shift: u32;
    const kRow1ContextMask: u32;
    const kRow1BitMask: u32;
    const kHasRow2: bool;
    const kRow2Shift: u32;
    const kRow2ContextMask: u32;
    const kRow2BitMask: u32;
    const kTrimHeight: bool;
    // Whether the progressive decoder checks for a pause only every 50 rows.
    const kPauseEvery50Rows: bool;
}

impl TemplateTraitsT for TemplateTraits<0> {
    const kTpContext: u32 = 0x9b25;
    const kContextMask: u32 = 0x7bf7;
    const kRow1Shift: u32 = 0;
    const kRow1ContextMask: u32 = 0x07f0;
    const kRow1BitMask: u32 = 0x0010;
    const kHasRow2: bool = true;
    const kRow2Shift: u32 = 6;
    const kRow2ContextMask: u32 = 0xf800;
    const kRow2BitMask: u32 = 0x0800;
    // TODO(crbug.com/567627774): Why is the height only trimmed for template 0?
    const kTrimHeight: bool = true;
    const kPauseEvery50Rows: bool = false;
}

impl TemplateTraitsT for TemplateTraits<1> {
    const kTpContext: u32 = 0x0795;
    const kContextMask: u32 = 0x0efb;
    const kRow1Shift: u32 = 1;
    const kRow1ContextMask: u32 = 0x01f8;
    const kRow1BitMask: u32 = 0x0008;
    const kHasRow2: bool = true;
    const kRow2Shift: u32 = 4;
    const kRow2ContextMask: u32 = 0x1e00;
    const kRow2BitMask: u32 = 0x0200;
    const kTrimHeight: bool = false;
    const kPauseEvery50Rows: bool = false;
}

impl TemplateTraitsT for TemplateTraits<2> {
    const kTpContext: u32 = 0x00e5;
    const kContextMask: u32 = 0x01bd;
    const kRow1Shift: u32 = 3;
    const kRow1ContextMask: u32 = 0x007c;
    const kRow1BitMask: u32 = 0x0004;
    const kHasRow2: bool = true;
    const kRow2Shift: u32 = 1;
    const kRow2ContextMask: u32 = 0x0380;
    const kRow2BitMask: u32 = 0x0080;
    const kTrimHeight: bool = false;
    const kPauseEvery50Rows: bool = true;
}

impl TemplateTraitsT for TemplateTraits<3> {
    const kTpContext: u32 = 0x0195;
    const kContextMask: u32 = 0x01f7;
    const kRow1Shift: u32 = 1;
    const kRow1ContextMask: u32 = 0x03f0;
    const kRow1BitMask: u32 = 0x0010;
    // Template 3 only looks one row up. kRow2Shift and kRow2ContextMask are
    // only used under `if Traits::kHasRow2`.
    const kHasRow2: bool = false;
    const kRow2Shift: u32 = 0;
    const kRow2ContextMask: u32 = 0;
    const kRow2BitMask: u32 = 0;
    const kTrimHeight: bool = false;
    const kPauseEvery50Rows: bool = false;
}

// The generic region templates again, for the unoptimized decoders that handle
// any AT pixel positions.
struct UnoptTemplateTraits<const kTemplate: i32>;

trait UnoptTemplateTraitsT {
    const kTemplate: i32;
    type OptTraits: TemplateTraitsT;
    const kTpContext: u32;
    const kHasRow2: bool;
    // The number of context pixels in the current row and in the rows above,
    // and how many of a row above's are to the right of the current pixel.
    const kCurrentRowPixels: i32;
    const kRow1Pixels: i32;
    const kRow1PixelsAhead: i32;
    const kRow2Pixels: i32;
    const kRow2PixelsAhead: i32;
}

impl UnoptTemplateTraitsT for UnoptTemplateTraits<0> {
    const kTemplate: i32 = 0;
    type OptTraits = TemplateTraits<0>;
    const kTpContext: u32 = TemplateTraits::<0>::kTpContext;
    const kHasRow2: bool = true;
    const kCurrentRowPixels: i32 = 4;
    const kRow1Pixels: i32 = 5;
    const kRow1PixelsAhead: i32 = 2;
    const kRow2Pixels: i32 = 3;
    const kRow2PixelsAhead: i32 = 1;
}

impl UnoptTemplateTraitsT for UnoptTemplateTraits<1> {
    const kTemplate: i32 = 1;
    type OptTraits = TemplateTraits<1>;
    const kTpContext: u32 = TemplateTraits::<1>::kTpContext;
    const kHasRow2: bool = true;
    const kCurrentRowPixels: i32 = 3;
    const kRow1Pixels: i32 = 5;
    const kRow1PixelsAhead: i32 = 2;
    const kRow2Pixels: i32 = 4;
    const kRow2PixelsAhead: i32 = 2;
}

impl UnoptTemplateTraitsT for UnoptTemplateTraits<2> {
    const kTemplate: i32 = 2;
    type OptTraits = TemplateTraits<2>;
    const kTpContext: u32 = TemplateTraits::<2>::kTpContext;
    const kHasRow2: bool = true;
    const kCurrentRowPixels: i32 = 2;
    const kRow1Pixels: i32 = 4;
    const kRow1PixelsAhead: i32 = 1;
    const kRow2Pixels: i32 = 3;
    const kRow2PixelsAhead: i32 = 1;
}

impl UnoptTemplateTraitsT for UnoptTemplateTraits<3> {
    const kTemplate: i32 = 3;
    type OptTraits = TemplateTraits<3>;
    const kTpContext: u32 = TemplateTraits::<3>::kTpContext;
    const kHasRow2: bool = false;
    const kCurrentRowPixels: i32 = 4;
    const kRow1Pixels: i32 = 5;
    const kRow1PixelsAhead: i32 = 1;
    // Template 3 only looks one row up. kRow2Pixels and kRow2PixelsAhead are
    // only used under `if Traits::kHasRow2`.
    const kRow2Pixels: i32 = 0;
    const kRow2PixelsAhead: i32 = 0;
}

struct LineLayout {
    full_bytes: u32,
    // Range of values is [1, 8].
    last_byte_bits: u32,
}

// The context of a pixel whose neighbors are all black, for an optimized
// template whose context advances as
// ((context & context_mask) << 1) | pixel | bit_mask2 | bit_mask1.
const fn AllBlackContext(context_mask: u32, bit_mask2: u32, bit_mask1: u32) -> u32 {
    let mut context: u32 = 0;
    let mut i = 0;
    while i < 32 {
        context = ((context & context_mask) << 1) | 1 | bit_mask2 | bit_mask1;
        i += 1;
    }
    context
}

// fxcrt::GetUInt32MSBFirst()
#[inline]
fn GetUInt32MSBFirst(span: &[u8]) -> u32 {
    u32::from_be_bytes([span[0], span[1], span[2], span[3]])
}

// Tries to decode output bytes in one step, starting with the byte at `cc`.
// Where the current context is all white and the eight bits the rows above
// bring into the context next are too, the context stays the same for all
// eight pixels as long as they come out white. If white is that context's
// more probable symbol and the decoder can tell that eight of those decodes
// take its common path, that is the whole byte. All black works the same
// way. Scans are mostly white paper, and a trained white context has a tiny
// Qe, so this covers most of a scan.
//
// After such a byte the context is still all white (or all black), so this
// goes on 32 pixels at a time for as long as the rows above bring in only
// that color and the decoder stays on its common path.
//
// `val_prev2` and `val_prev1` are the caller's shift registers of the rows
// above, already holding the byte after `cc`. Returns the number of bytes
// written to `out`, 0 if none, and advances the shift registers past them.
#[inline]
fn DecodeUniformBytes<Traits: TemplateTraitsT>(
    decoder: &mut CJBig2_ArithDecoder,
    contexts: &[JBig2ArithCtx],
    context: u32,
    prev2: &[u8],
    prev1: &[u8],
    out: &mut [u8],
    cc: u32,
    full_bytes: u32,
    val_prev2: &mut u32,
    val_prev1: &mut u32,
) -> u32 {
    // The bits the rows above bring into the context over a byte's 8 pixels.
    let kMask2: u32 = const { Traits::kRow2BitMask * 0xff };
    let kMask1: u32 = const { (Traits::kRow1BitMask << Traits::kRow1Shift) * 0xff };
    let kAllBlack: u32 =
        const { AllBlackContext(Traits::kContextMask, Traits::kRow2BitMask, Traits::kRow1BitMask) };
    if decoder.IsComplete() {
        return 0;
    }
    let value: u8;
    if context == 0 {
        value = 0;
    } else if context == kAllBlack {
        value = 0xff;
    } else {
        return 0;
    }
    let expect2: u32 = if value != 0 { kMask2 } else { 0 };
    let expect1: u32 = if value != 0 { kMask1 } else { 0 };
    let cx = &contexts[context as usize];
    if (*val_prev2 & kMask2) != expect2
        || (*val_prev1 & kMask1) != expect1
        || cx.MPS() != (value & 1) as u32
        || !decoder.DecodeMpsRun(cx, 8)
    {
        return 0;
    }
    out[cc as usize] = value;
    let mut count: u32 = 1;
    // Shifting four more bytes into a shift register at once: `next` below is
    // what four steps of `val = (val << 8) | (byte << shift)` leave, above the
    // 32 bits they keep. A byte's mask is 8 consecutive bits, so the four
    // bytes' masks are the 32 consecutive bits starting at the mask's lowest.
    let expect32: u32 = if value != 0 { 0xffffffff } else { 0 };
    while cc + count + 4 <= full_bytes {
        let next_byte = (cc + count + 1) as usize;
        let mut next2: u64 = 0;
        if Traits::kHasRow2 {
            next2 = ((*val_prev2 as u64) << 32)
                | ((GetUInt32MSBFirst(&prev2[next_byte..][..4]) as u64) << Traits::kRow2Shift);
            if (next2 >> kMask2.trailing_zeros()) as u32 != expect32 {
                break;
            }
        }
        let next1: u64 =
            ((*val_prev1 as u64) << 32) | GetUInt32MSBFirst(&prev1[next_byte..][..4]) as u64;
        if (next1 >> kMask1.trailing_zeros()) as u32 != expect32 || !decoder.DecodeMpsRun(cx, 32) {
            break;
        }
        *val_prev2 = next2 as u32;
        *val_prev1 = next1 as u32;
        out[(cc + count) as usize..][..4].fill(value);
        count += 4;
    }
    count
}

// `prev1` and `prev2` are the two rows above `row`.
// Returns false if data runs out.
#[inline]
fn DecodeOpt3Row<Traits: TemplateTraitsT>(
    decoder: &mut CJBig2_ArithDecoder,
    contexts: &mut [JBig2ArithCtx],
    row: u32,
    prev2: &[u8],
    prev1: &[u8],
    line: &mut [u8],
    layout: &LineLayout,
) -> bool {
    if row < (if Traits::kHasRow2 { 2 } else { 1 }) {
        let has_prev1 = row > 0;
        let mut val_prev: u32 = if has_prev1 { prev1[0] as u32 } else { 0 };
        let mut context: u32 = (val_prev >> Traits::kRow1Shift) & Traits::kRow1ContextMask;
        for cc in 0..layout.full_bytes {
            if has_prev1 {
                val_prev = (val_prev << 8) | prev1[cc as usize + 1] as u32;
            }
            let mut byte: u8 = 0;
            for k in (0..=7).rev() {
                if decoder.IsComplete() {
                    return false;
                }
                let bit = decoder.Decode(&mut contexts[context as usize]) as u32;
                byte |= (bit << k) as u8;
                context = ((context & Traits::kContextMask) << 1)
                    | bit
                    | ((val_prev >> (k + Traits::kRow1Shift)) & Traits::kRow1BitMask);
            }
            line[cc as usize] = byte;
        }
        val_prev <<= 8;
        let mut byte: u8 = 0;
        for k in 0..layout.last_byte_bits {
            if decoder.IsComplete() {
                return false;
            }
            let bit = decoder.Decode(&mut contexts[context as usize]) as u32;
            byte |= (bit << (7 - k)) as u8;
            context = ((context & Traits::kContextMask) << 1)
                | bit
                | ((val_prev >> (7 - k + Traits::kRow1Shift)) & Traits::kRow1BitMask);
        }
        line[layout.full_bytes as usize] = byte;
        return true;
    }

    let mut val_prev2: u32 = 0;
    let mut context: u32 = 0;
    if Traits::kHasRow2 {
        val_prev2 = (prev2[0] as u32) << Traits::kRow2Shift;
        context = val_prev2 & Traits::kRow2ContextMask;
    }
    let mut val_prev1: u32 = prev1[0] as u32;
    context |= (val_prev1 >> Traits::kRow1Shift) & Traits::kRow1ContextMask;
    let mut cc: u32 = 0;
    while cc < layout.full_bytes {
        if Traits::kHasRow2 {
            val_prev2 = (val_prev2 << 8) | ((prev2[cc as usize + 1] as u32) << Traits::kRow2Shift);
        }
        val_prev1 = (val_prev1 << 8) | prev1[cc as usize + 1] as u32;
        let uniform = DecodeUniformBytes::<Traits>(
            decoder,
            contexts,
            context,
            prev2,
            prev1,
            line,
            cc,
            layout.full_bytes,
            &mut val_prev2,
            &mut val_prev1,
        );
        if uniform != 0 {
            cc += uniform;
            continue;
        }
        let mut byte: u8 = 0;
        for k in (0..=7).rev() {
            if decoder.IsComplete() {
                return false;
            }
            let bit = decoder.Decode(&mut contexts[context as usize]) as u32;
            byte |= (bit << k) as u8;
            context = ((context & Traits::kContextMask) << 1)
                | bit
                | ((val_prev2 >> k) & Traits::kRow2BitMask)
                | ((val_prev1 >> (k + Traits::kRow1Shift)) & Traits::kRow1BitMask);
        }
        line[cc as usize] = byte;
        cc += 1;
    }
    val_prev2 <<= 8;
    val_prev1 <<= 8;
    let mut byte: u8 = 0;
    for k in 0..layout.last_byte_bits {
        if decoder.IsComplete() {
            return false;
        }
        let bit = decoder.Decode(&mut contexts[context as usize]) as u32;
        byte |= (bit << (7 - k)) as u8;
        context = ((context & Traits::kContextMask) << 1)
            | bit
            | ((val_prev2 >> (7 - k)) & Traits::kRow2BitMask)
            | ((val_prev1 >> (7 - k + Traits::kRow1Shift)) & Traits::kRow1BitMask);
    }
    line[layout.full_bytes as usize] = byte;
    true
}

fn GetLineLayout(width: u32) -> LineLayout {
    assert!(width > 0);
    // Note that this deliberately represents 8 bits as:
    // full_bytes = 0 and last_byte_bits = 8.
    LineLayout { full_bytes: (width - 1) / 8, last_byte_bits: ((width - 1) & 7) + 1 }
}

pub struct ProgressiveArithDecodeState<'x, 's, 'a> {
    pub pImage: &'x mut Option<Box<CJBig2_Image>>,
    pub pArithDecoder: &'x mut CJBig2_ArithDecoder<'s, 'a>,
    pub gbContexts: &'x mut [JBig2ArithCtx],
    pub pPause: Option<&'x dyn PauseIndicatorIface>,
}

pub struct CJBig2_GRDProc<'k> {
    pub MMR: bool,
    pub TPGDON: bool,
    pub USESKIP: bool,
    pub GBTEMPLATE: u8,
    pub GBW: u32,
    pub GBH: u32,
    pub SKIP: Option<&'k CJBig2_Image>,
    pub GBAT: [i8; 8],

    // The C++ code also keeps spans of the current row and of the two rows
    // above it in `line_`, `line_prev1_` and `line_prev2_` while a decode is
    // paused. A Rust struct cannot hold on to slices of an image it does not
    // own, so this gets them from the image and `loop_index_` instead, see
    // ProgressiveDecodeArithOpt3().
    loop_index_: u32,
    progressive_status_: FXCODEC_STATUS,
    decode_type_: u16,
    ltp_: i32,
    replace_rect_: FX_RECT,
}

impl<'k> CJBig2_GRDProc<'k> {
    pub fn new() -> Self {
        Self {
            MMR: false,
            TPGDON: false,
            USESKIP: false,
            GBTEMPLATE: 0,
            GBW: 0,
            GBH: 0,
            SKIP: None,
            GBAT: [0; 8],
            loop_index_: 0,
            progressive_status_: FXCODEC_STATUS::kFrameReady,
            decode_type_: 0,
            ltp_: 0,
            replace_rect_: FX_RECT::default(),
        }
    }

    fn UseTemplate0Opt3(&self) -> bool {
        (self.GBAT[0] == 3)
            && (self.GBAT[1] == -1)
            && (self.GBAT[2] == -3)
            && (self.GBAT[3] == -1)
            && (self.GBAT[4] == 2)
            && (self.GBAT[5] == -2)
            && (self.GBAT[6] == -2)
            && (self.GBAT[7] == -2)
            && !self.USESKIP
    }

    fn UseTemplate1Opt3(&self) -> bool {
        (self.GBAT[0] == 3) && (self.GBAT[1] == -1) && !self.USESKIP
    }

    fn UseTemplate23Opt3(&self) -> bool {
        (self.GBAT[0] == 2) && (self.GBAT[1] == -1) && !self.USESKIP
    }

    pub fn DecodeArith(
        &mut self,
        pArithDecoder: &mut CJBig2_ArithDecoder,
        gbContexts: &mut [JBig2ArithCtx],
    ) -> Option<Box<CJBig2_Image>> {
        if !CJBig2_Image::IsValidImageSize(self.GBW as i32, self.GBH as i32) {
            return Some(Box::new(CJBig2_Image::new(self.GBW as i32, self.GBH as i32)));
        }

        let mut image: Option<Box<CJBig2_Image>> = None;
        let mut state = ProgressiveArithDecodeState {
            pImage: &mut image,
            pArithDecoder,
            gbContexts,
            pPause: None,
        };
        let status = self.StartDecodeArith(&mut state);
        self.FinishDecode();
        if status != FXCODEC_STATUS::kDecodeFinished {
            return None;
        }
        image
    }

    pub fn StartDecodeArith(&mut self, pState: &mut ProgressiveArithDecodeState) -> FXCODEC_STATUS {
        if !CJBig2_Image::IsValidImageSize(self.GBW as i32, self.GBH as i32) {
            self.progressive_status_ = FXCODEC_STATUS::kDecodeFinished;
            return FXCODEC_STATUS::kDecodeFinished;
        }
        self.progressive_status_ = FXCODEC_STATUS::kDecodeReady;
        let pImage = &mut *pState.pImage;
        if pImage.is_none() {
            *pImage = Some(Box::new(CJBig2_Image::new(self.GBW as i32, self.GBH as i32)));
        }
        if !pImage.as_ref().unwrap().has_data() {
            *pImage = None;
            self.progressive_status_ = FXCODEC_STATUS::kError;
            return FXCODEC_STATUS::kError;
        }
        pImage.as_mut().unwrap().Fill(false);
        self.decode_type_ = 1;
        self.ltp_ = 0;
        self.loop_index_ = 0;
        self.ProgressiveDecodeArith(pState)
    }

    fn ProgressiveDecodeArith(
        &mut self,
        pState: &mut ProgressiveArithDecodeState,
    ) -> FXCODEC_STATUS {
        let iline = self.loop_index_ as i32;

        self.progressive_status_ = match self.GBTEMPLATE {
            0 => {
                if self.UseTemplate0Opt3() {
                    self.ProgressiveDecodeArithOpt3::<TemplateTraits<0>>(pState)
                } else {
                    self.ProgressiveDecodeArithUnopt::<UnoptTemplateTraits<0>>(pState)
                }
            }
            1 => {
                if self.UseTemplate1Opt3() {
                    self.ProgressiveDecodeArithOpt3::<TemplateTraits<1>>(pState)
                } else {
                    self.ProgressiveDecodeArithUnopt::<UnoptTemplateTraits<1>>(pState)
                }
            }
            2 => {
                if self.UseTemplate23Opt3() {
                    self.ProgressiveDecodeArithOpt3::<TemplateTraits<2>>(pState)
                } else {
                    self.ProgressiveDecodeArithUnopt::<UnoptTemplateTraits<2>>(pState)
                }
            }
            _ => {
                if self.UseTemplate23Opt3() {
                    self.ProgressiveDecodeArithOpt3::<TemplateTraits<3>>(pState)
                } else {
                    self.ProgressiveDecodeArithUnopt::<UnoptTemplateTraits<3>>(pState)
                }
            }
        };
        let pImage = pState.pImage.as_deref().unwrap();
        self.replace_rect_.left = 0;
        self.replace_rect_.right = pImage.width();
        self.replace_rect_.top = iline;
        self.replace_rect_.bottom = self.loop_index_ as i32;
        if self.progressive_status_ == FXCODEC_STATUS::kDecodeFinished {
            self.loop_index_ = 0;
        }

        self.progressive_status_
    }

    pub fn StartDecodeMMR(
        &mut self,
        pImage: &mut Option<Box<CJBig2_Image>>,
        pStream: &mut CJBig2_BitStream,
    ) -> FXCODEC_STATUS {
        let mut image = Box::new(CJBig2_Image::new(self.GBW as i32, self.GBH as i32));
        let stride = image.stride();
        let image_span = image.span_mut();
        if image_span.is_empty() {
            *pImage = None;
            self.progressive_status_ = FXCODEC_STATUS::kError;
            return self.progressive_status_;
        }
        let mut bitpos = pStream.getBitPos();
        bitpos = FaxModule::FaxG4Decode(
            pStream.getBufSpan(),
            bitpos,
            self.GBW as i32,
            self.GBH as i32,
            stride,
            image_span,
        );
        pStream.setBitPos(bitpos);
        for elem in image.span_mut() {
            *elem = !*elem;
        }

        self.progressive_status_ = FXCODEC_STATUS::kDecodeFinished;
        self.replace_rect_.left = 0;
        self.replace_rect_.right = image.width();
        self.replace_rect_.top = 0;
        self.replace_rect_.bottom = image.height();
        *pImage = Some(image);
        self.progressive_status_
    }

    pub fn ContinueDecode(&mut self, pState: &mut ProgressiveArithDecodeState) -> FXCODEC_STATUS {
        if self.progressive_status_ != FXCODEC_STATUS::kDecodeToBeContinued {
            return self.progressive_status_;
        }

        if self.decode_type_ != 1 {
            self.progressive_status_ = FXCODEC_STATUS::kError;
            return self.progressive_status_;
        }
        self.ProgressiveDecodeArith(pState)
    }

    // The C++ code drops `line_`, `line_prev1_` and `line_prev2_` here. See the
    // comment at `loop_index_` for why there is nothing to do here.
    pub fn FinishDecode(&mut self) {}

    pub fn GetReplaceRect(&self) -> &FX_RECT {
        &self.replace_rect_
    }

    // The decoders for the nominal AT pixel positions of each template.
    fn ProgressiveDecodeArithOpt3<Traits: TemplateTraitsT>(
        &mut self,
        pState: &mut ProgressiveArithDecodeState,
    ) -> FXCODEC_STATUS {
        let pImage = pState.pImage.as_deref_mut().unwrap();
        let stride = pImage.stride() as usize;

        let layout = GetLineLayout(self.GBW);
        let height: u32 = if Traits::kTrimHeight { self.GBH & 0x7fffffff } else { self.GBH };
        while self.loop_index_ < height {
            if self.TPGDON {
                if pState.pArithDecoder.IsComplete() {
                    return FXCODEC_STATUS::kError;
                }

                self.ltp_ ^= pState
                    .pArithDecoder
                    .Decode(&mut pState.gbContexts[Traits::kTpContext as usize]);
            }
            // The C++ code's `line_`, `line_prev1_` and `line_prev2_`. The C++
            // code's AdvanceLine() moves them down a row. Here, that happens
            // when `loop_index_` increases.
            let line_index = self.loop_index_ as usize * stride;
            let (above, line_) = pImage.span_mut().split_at_mut(line_index);
            let line_ = &mut line_[..stride];
            let line_prev1_: &[u8] =
                if self.loop_index_ >= 1 { &above[line_index - stride..] } else { &[] };
            let line_prev2_: &[u8] = if self.loop_index_ >= 2 {
                &above[line_index - 2 * stride..][..stride]
            } else {
                &[]
            };
            if self.ltp_ != 0 {
                // The C++ code's CopyPrevLine().
                if !line_prev1_.is_empty() {
                    line_.copy_from_slice(line_prev1_);
                }
            } else if !DecodeOpt3Row::<Traits>(
                pState.pArithDecoder,
                pState.gbContexts,
                self.loop_index_,
                line_prev2_,
                line_prev1_,
                line_,
                &layout,
            ) {
                return FXCODEC_STATUS::kError;
            }

            if let Some(pPause) = pState.pPause {
                if (!Traits::kPauseEvery50Rows || self.loop_index_ % 50 == 0)
                    && pPause.NeedToPauseNow()
                {
                    self.loop_index_ += 1;
                    self.progressive_status_ = FXCODEC_STATUS::kDecodeToBeContinued;
                    return FXCODEC_STATUS::kDecodeToBeContinued;
                }
            }
            self.loop_index_ += 1;
        }
        self.progressive_status_ = FXCODEC_STATUS::kDecodeFinished;
        FXCODEC_STATUS::kDecodeFinished
    }

    // The decoders for any AT pixel positions, and for USESKIP.
    fn ProgressiveDecodeArithUnopt<Traits: UnoptTemplateTraitsT>(
        &mut self,
        pState: &mut ProgressiveArithDecodeState,
    ) -> FXCODEC_STATUS {
        // The context is, from bit 0 up: the current row's pixels, AT pixel 1,
        // row 1's pixels, AT pixels 2 and 3 (template 0 only), row 2's pixels,
        // AT pixel 4 (template 0 only).
        let kHasFourAtPixels: bool = const { Traits::kTemplate == 0 };
        let kAt1Shift: i32 = const { Traits::kCurrentRowPixels };
        let kRow1Shift: i32 = const { Traits::kCurrentRowPixels + 1 };
        let kAt2Shift: i32 = const { Traits::kCurrentRowPixels + 1 + Traits::kRow1Pixels };
        let kRow2Shift: i32 = const {
            Traits::kCurrentRowPixels
                + 1
                + Traits::kRow1Pixels
                + (if Traits::kTemplate == 0 { 2 } else { 0 })
        };
        let kCurrentRowMask: u32 = const { (1 << Traits::kCurrentRowPixels) - 1 };
        let kRow1Mask: u32 = const { (1 << Traits::kRow1Pixels) - 1 };

        // At their nominal positions, the AT pixels extend the rows' runs of
        // context bits. That is the layout the optimized decoders' masks
        // describe.
        const {
            let kAt1Shift = Traits::kCurrentRowPixels;
            let kAt2Shift = Traits::kCurrentRowPixels + 1 + Traits::kRow1Pixels;
            let kRow2Shift = kAt2Shift + (if Traits::kTemplate == 0 { 2 } else { 0 });
            let kExtraAtPixels: i32 = if Traits::kTemplate == 0 { 1 } else { 0 };
            assert!(Traits::OptTraits::kRow1BitMask == 1u32 << kAt1Shift);
            assert!(
                Traits::OptTraits::kRow1ContextMask
                    == (1u32 << (kAt2Shift + kExtraAtPixels)) - (1u32 << kAt1Shift)
            );
            if Traits::kHasRow2 {
                assert!(Traits::OptTraits::kRow2BitMask == 1u32 << (kRow2Shift - kExtraAtPixels));
                assert!(
                    Traits::OptTraits::kRow2ContextMask
                        == (1u32 << (kRow2Shift + Traits::kRow2Pixels + kExtraAtPixels))
                            - (1u32 << (kRow2Shift - kExtraAtPixels))
                );
            }
        }

        let pImage = pState.pImage.as_deref_mut().unwrap();
        let gbContexts = &mut *pState.gbContexts;
        let pArithDecoder = &mut *pState.pArithDecoder;
        let mut row_write: JBig2Line = pImage.GetLine(self.loop_index_.wrapping_sub(1) as i32);
        let mut row_prev1: JBig2Line = pImage.GetLine(self.loop_index_.wrapping_sub(2) as i32);
        let mut row_prev2: JBig2Line;
        while self.loop_index_ < self.GBH {
            row_prev2 = row_prev1;
            row_prev1 = row_write;
            row_write = pImage.GetLine(self.loop_index_ as i32);
            if self.TPGDON {
                if pArithDecoder.IsComplete() {
                    return FXCODEC_STATUS::kError;
                }

                self.ltp_ ^= pArithDecoder.Decode(&mut gbContexts[Traits::kTpContext as usize]);
            }
            if self.ltp_ != 0 {
                pImage.CopyLine(row_write, row_prev1);
            } else {
                let mut row_skip = JBig2Line::default();
                if self.USESKIP {
                    row_skip = self.SKIP.unwrap().GetLine(self.loop_index_ as i32);
                }
                let row_gbat0: JBig2Line =
                    pImage.GetLine((self.loop_index_ as i32).wrapping_add(self.GBAT[1] as i32));
                let mut row_gbat1 = JBig2Line::default();
                let mut row_gbat2 = JBig2Line::default();
                let mut row_gbat3 = JBig2Line::default();
                if kHasFourAtPixels {
                    row_gbat1 =
                        pImage.GetLine((self.loop_index_ as i32).wrapping_add(self.GBAT[3] as i32));
                    row_gbat2 =
                        pImage.GetLine((self.loop_index_ as i32).wrapping_add(self.GBAT[5] as i32));
                    row_gbat3 =
                        pImage.GetLine((self.loop_index_ as i32).wrapping_add(self.GBAT[7] as i32));
                }

                let mut val_prev2: u32 = 0;
                if Traits::kHasRow2 {
                    for i in 0..=Traits::kRow2PixelsAhead {
                        val_prev2 = (val_prev2 << 1) | pImage.GetPixel(i, row_prev2) as u32;
                    }
                }
                let mut val_prev1: u32 = 0;
                for i in 0..=Traits::kRow1PixelsAhead {
                    val_prev1 = (val_prev1 << 1) | pImage.GetPixel(i, row_prev1) as u32;
                }
                let mut val_current: u32 = 0;
                for w in 0..self.GBW {
                    let w = w as i32;
                    let mut bVal: i32 = 0;
                    if !self.USESKIP || self.SKIP.unwrap().GetPixel(w, row_skip) == 0 {
                        let mut CONTEXT: u32 = val_current;
                        CONTEXT |= (pImage.GetPixel(w.wrapping_add(self.GBAT[0] as i32), row_gbat0)
                            as u32)
                            << kAt1Shift;
                        CONTEXT |= val_prev1 << kRow1Shift;
                        if kHasFourAtPixels {
                            CONTEXT |= (pImage
                                .GetPixel(w.wrapping_add(self.GBAT[2] as i32), row_gbat1)
                                as u32)
                                << kAt2Shift;
                            CONTEXT |= (pImage
                                .GetPixel(w.wrapping_add(self.GBAT[4] as i32), row_gbat2)
                                as u32)
                                << (kAt2Shift + 1);
                            CONTEXT |= (pImage
                                .GetPixel(w.wrapping_add(self.GBAT[6] as i32), row_gbat3)
                                as u32)
                                << (kRow2Shift + Traits::kRow2Pixels);
                        }
                        if Traits::kHasRow2 {
                            CONTEXT |= val_prev2 << kRow2Shift;
                        }
                        if pArithDecoder.IsComplete() {
                            return FXCODEC_STATUS::kError;
                        }

                        bVal = pArithDecoder.Decode(&mut gbContexts[CONTEXT as usize]);
                    }
                    if bVal != 0 {
                        pImage.SetPixel(w, row_write, bVal);
                    }
                    if Traits::kHasRow2 {
                        val_prev2 = ((val_prev2 << 1)
                            | pImage.GetPixel(w + Traits::kRow2PixelsAhead + 1, row_prev2) as u32)
                            & ((1 << Traits::kRow2Pixels) - 1);
                    }
                    val_prev1 = ((val_prev1 << 1)
                        | pImage.GetPixel(w + Traits::kRow1PixelsAhead + 1, row_prev1) as u32)
                        & kRow1Mask;
                    val_current = ((val_current << 1) | bVal as u32) & kCurrentRowMask;
                }
            }
            if let Some(pPause) = pState.pPause {
                if pPause.NeedToPauseNow() {
                    self.loop_index_ += 1;
                    self.progressive_status_ = FXCODEC_STATUS::kDecodeToBeContinued;
                    return FXCODEC_STATUS::kDecodeToBeContinued;
                }
            }
            self.loop_index_ += 1;
        }
        self.progressive_status_ = FXCODEC_STATUS::kDecodeFinished;
        FXCODEC_STATUS::kDecodeFinished
    }
}
