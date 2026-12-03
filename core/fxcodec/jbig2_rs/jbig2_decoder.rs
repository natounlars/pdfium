// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::{PauseIndicatorIface, FXCODEC_STATUS};
use crate::jbig2_context::CJBig2_Context;
use crate::jbig2_document_context::JBig2_DocumentContext;

// What C++ code sees of the decoder, and what the decoder uses of C++ code.
// The C++ code that calls this is in core/fxcodec/jbig2/jbig2_decoder.cpp.
//
// This is the only part of the decoder that is allowed to have unsafe code, and
// all of that is what the cxx macro expands to.
#[allow(unsafe_code)]
#[cxx::bridge(namespace = "fxcodec::jbig2_rs")]
mod ffi {
    unsafe extern "C++" {
        include!("core/fxcodec/jbig2_rs/jbig2_decoder_shim.h");

        // A PauseIndicatorIface*, which can be null.
        type PauseIndicator;
        fn IsNull(self: &PauseIndicator) -> bool;
        fn NeedToPauseNow(self: &PauseIndicator) -> bool;

        // FaxModule::FaxG4Decode() in core/fxcodec/fax/faxmodule.h.
        fn FaxG4Decode(
            src_buf: &[u8],
            starting_bitpos: u32,
            width: i32,
            height: i32,
            pitch: i32,
            dest_buf: &mut [u8],
        ) -> u32;
    }

    extern "Rust" {
        type JBig2_DocumentContext;
        fn CreateDocumentContext() -> Box<JBig2_DocumentContext>;
        fn HasGlobalContext(self: &JBig2_DocumentContext, key: u64) -> bool;

        type Jbig2Context<'a>;
        // cxx wants functions with explicit lifetimes to be `unsafe` here:
        // C++ callers have to get these right without a compiler's help.
        unsafe fn CreateContext<'a>() -> Box<Jbig2Context<'a>>;

        // Like Jbig2Decoder::StartDecode() in the C++ decoder, with the
        // differences that are described at Decode() below. `src_span` and
        // `dest_buf` must stay valid, and nothing else may use `dest_buf`,
        // until this or ContinueDecode() returns something other than
        // FXCODEC_STATUS::kDecodeToBeContinued, or until `pJbig2Context` is
        // destroyed.
        unsafe fn StartDecode<'a>(
            pJbig2Context: &mut Jbig2Context<'a>,
            pJBig2DocumentContext: &mut JBig2_DocumentContext,
            width: u32,
            height: u32,
            src_span: &'a [u8],
            src_key: u64,
            global_span: &[u8],
            global_key: u64,
            dest_buf: &'a mut [u8],
            dest_pitch: u32,
            pPause: &PauseIndicator,
            reject_large_regions_when_fuzzing: bool,
        ) -> i32;

        fn ContinueDecode(pJbig2Context: &mut Jbig2Context<'_>, pPause: &PauseIndicator) -> i32;
    }
}

// core/fxcodec/fax/faxmodule.h
pub struct FaxModule {}

impl FaxModule {
    pub fn FaxG4Decode(
        src_buf: &[u8],
        starting_bitpos: u32,
        width: i32,
        height: i32,
        pitch: i32,
        dest_buf: &mut [u8],
    ) -> u32 {
        ffi::FaxG4Decode(src_buf, starting_bitpos, width, height, pitch, dest_buf)
    }
}

impl PauseIndicatorIface for ffi::PauseIndicator {
    fn NeedToPauseNow(&self) -> bool {
        ffi::PauseIndicator::NeedToPauseNow(self)
    }
}

// The C++ code's `PauseIndicatorIface* pPause`.
fn GetPauseIndicatorIface(pPause: &ffi::PauseIndicator) -> Option<&dyn PauseIndicatorIface> {
    if pPause.IsNull() {
        return None;
    }
    Some(pPause)
}

fn CreateDocumentContext() -> Box<JBig2_DocumentContext> {
    Box::new(JBig2_DocumentContext::new())
}

fn CreateContext<'a>() -> Box<Jbig2Context<'a>> {
    Box::new(Jbig2Context::new())
}

// The C++ Jbig2Context also has the arguments of StartDecode() as fields.
// Nothing reads most of them, so this only has the one that is needed.
pub struct Jbig2Context<'a> {
    context_: Option<Box<CJBig2_Context<'a>>>,
}

impl Jbig2Context<'_> {
    pub fn new() -> Self {
        Self { context_: None }
    }
}

// The C++ code inverts the pixels in the destination buffer here once the
// decode is done. The context that is released here is what holds on to the
// destination buffer in Rust, so the caller of StartDecode() and
// ContinueDecode() has to do that instead.
fn Decode(pJbig2Context: &mut Jbig2Context, decode_success: bool) -> FXCODEC_STATUS {
    let status = pJbig2Context.context_.as_ref().unwrap().GetProcessingStatus();
    if status != FXCODEC_STATUS::kDecodeFinished {
        return status;
    }
    pJbig2Context.context_ = None;
    if !decode_success {
        return FXCODEC_STATUS::kError;
    }
    FXCODEC_STATUS::kDecodeFinished
}

fn StartDecode<'a>(
    pJbig2Context: &mut Jbig2Context<'a>,
    pJBig2DocumentContext: &mut JBig2_DocumentContext,
    width: u32,
    height: u32,
    src_span: &'a [u8],
    src_key: u64,
    global_span: &[u8],
    global_key: u64,
    dest_buf: &'a mut [u8],
    dest_pitch: u32,
    pPause: &ffi::PauseIndicator,
    reject_large_regions_when_fuzzing: bool,
) -> i32 {
    let pPause = GetPauseIndicatorIface(pPause);
    // Fx2DSizeOrDie(height, dest_pitch)
    dest_buf[..(height as usize).checked_mul(dest_pitch as usize).unwrap()].fill(0);
    let mut global_context: Option<std::rc::Rc<CJBig2_Context<'static>>> = None;
    if global_key != 0 {
        global_context = pJBig2DocumentContext.GetGlobalContext(global_key);
    }
    if global_context.is_none() && !global_span.is_empty() {
        global_context = CJBig2_Context::CreateGlobal(global_span, global_key);
        let Some(global_context) = &global_context else {
            return FXCODEC_STATUS::kError as i32;
        };
        if global_key != 0 {
            pJBig2DocumentContext.AddGlobalContext(global_key, global_context.clone());
        }
    }
    pJbig2Context.context_ = Some(CJBig2_Context::Create(global_context, src_span, src_key));
    let context_ = pJbig2Context.context_.as_mut().unwrap();
    if reject_large_regions_when_fuzzing {
        context_.RejectLargeRegionsWhenFuzzing();
    }
    let succeeded =
        context_.GetFirstPage(dest_buf, width as i32, height as i32, dest_pitch as i32, pPause);
    Decode(pJbig2Context, succeeded) as i32
}

fn ContinueDecode(pJbig2Context: &mut Jbig2Context, pPause: &ffi::PauseIndicator) -> i32 {
    let pPause = GetPauseIndicatorIface(pPause);
    let succeeded = pJbig2Context.context_.as_mut().unwrap().Continue(pPause);
    Decode(pJbig2Context, succeeded) as i32
}
