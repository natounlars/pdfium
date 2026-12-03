// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

//! A Rust port of the JBIG2 decoder in core/fxcodec/jbig2.
//!
//! Each file here is a port of the C++ file of the same name over there, and
//! is deliberately kept as close to it as Rust allows: same names, same
//! structure, same order. That is why this crate does not follow Rust naming
//! conventions.

#![deny(unsafe_code)]
#![allow(non_camel_case_types)]
#![allow(non_snake_case)]
#![allow(non_upper_case_globals)]
#![allow(clippy::needless_return)]
#![allow(clippy::too_many_arguments)]
#![allow(clippy::new_without_default)]
#![allow(clippy::collapsible_else_if)]
#![allow(clippy::collapsible_if)]
#![allow(clippy::needless_range_loop)]
#![allow(clippy::manual_range_contains)]

mod fxcrt;
mod jbig2_arith_decoder;
mod jbig2_arith_int_decoder;
mod jbig2_bit_stream;
#[cfg(test)]
mod jbig2_bit_stream_unittest;
mod jbig2_context;
mod jbig2_decoder;
mod jbig2_define;
mod jbig2_document_context;
mod jbig2_grd_proc;
mod jbig2_grrd_proc;
mod jbig2_htrd_proc;
mod jbig2_huffman_decoder;
mod jbig2_huffman_table;
mod jbig2_image;
#[cfg(test)]
mod jbig2_image_unittest;
mod jbig2_page;
mod jbig2_pattern_dict;
mod jbig2_pdd_proc;
mod jbig2_sdd_proc;
mod jbig2_segment;
mod jbig2_symbol_dict;
mod jbig2_trd_proc;
