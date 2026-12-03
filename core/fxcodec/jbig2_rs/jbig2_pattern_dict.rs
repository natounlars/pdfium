// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::jbig2_image::CJBig2_Image;

pub struct CJBig2_PatternDict {
    pub NUMPATS: u32,
    pub HDPATS: Vec<Option<Box<CJBig2_Image>>>,
}

impl CJBig2_PatternDict {
    pub fn new(dict_size: u32) -> Self {
        let mut HDPATS = Vec::new();
        HDPATS.resize_with(dict_size as usize, || None);
        Self { NUMPATS: dict_size, HDPATS }
    }
}
