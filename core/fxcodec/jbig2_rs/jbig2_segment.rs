// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::jbig2_huffman_table::CJBig2_HuffmanTable;
use crate::jbig2_image::CJBig2_Image;
use crate::jbig2_pattern_dict::CJBig2_PatternDict;
use crate::jbig2_symbol_dict::CJBig2_SymbolDict;

#[allow(dead_code)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum JBig2_SegmentState {
    JBIG2_SEGMENT_HEADER_UNPARSED,
    JBIG2_SEGMENT_DATA_UNPARSED,
    JBIG2_SEGMENT_PARSE_COMPLETE,
    JBIG2_SEGMENT_PAUSED,
    JBIG2_SEGMENT_ERROR,
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub enum JBig2_ResultType {
    JBIG2_VOID_POINTER = 0,
    JBIG2_IMAGE_POINTER,
    JBIG2_SYMBOL_DICT_POINTER,
    JBIG2_PATTERN_DICT_POINTER,
    JBIG2_HUFFMAN_TABLE_POINTER,
}

// The C++ code has a union of a byte `c` and of a struct `s` of bit fields
// here. This has `c`, and a function for each of the bit fields.
#[derive(Clone, Copy, Default)]
pub struct JBig2_SegmentFlags {
    pub c: u8,
}

impl JBig2_SegmentFlags {
    pub fn r#type(&self) -> u8 {
        self.c & 0x3f
    }
    pub fn page_association_size(&self) -> u8 {
        (self.c >> 6) & 1
    }
    #[allow(dead_code)]
    pub fn deferred_non_retain(&self) -> u8 {
        self.c >> 7
    }
}

pub struct CJBig2_Segment {
    pub number_: u32,
    pub flags_: JBig2_SegmentFlags,
    pub referred_to_segment_count_: i32,
    pub referred_to_segment_numbers_: Vec<u32>,
    pub page_association_: u32,
    pub data_length_: u32,
    #[allow(dead_code)]
    pub header_length_: u32,
    pub data_offset_: u32,
    pub state_: JBig2_SegmentState,
    pub result_type_: JBig2_ResultType,
    pub symbol_dict_: Option<Box<CJBig2_SymbolDict>>,
    pub pattern_dict_: Option<Box<CJBig2_PatternDict>>,
    pub image_: Option<Box<CJBig2_Image>>,
    pub huffman_table_: Option<Box<CJBig2_HuffmanTable>>,
}

impl CJBig2_Segment {
    pub fn new() -> Self {
        Self {
            number_: 0,
            flags_: JBig2_SegmentFlags::default(),
            referred_to_segment_count_: 0,
            referred_to_segment_numbers_: Vec::new(),
            page_association_: 0,
            data_length_: 0,
            header_length_: 0,
            data_offset_: 0,
            state_: JBig2_SegmentState::JBIG2_SEGMENT_HEADER_UNPARSED,
            result_type_: JBig2_ResultType::JBIG2_VOID_POINTER,
            symbol_dict_: None,
            pattern_dict_: None,
            image_: None,
            huffman_table_: None,
        }
    }
}
