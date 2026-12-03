// Copyright 2015 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#[derive(Clone, Copy, Default)]
pub struct JBig2RegionInfo {
    pub width: i32,
    pub height: i32,
    pub x: i32,
    pub y: i32,
    pub flags: u8,
}

pub const kJBig2OOB: i32 = 1;

// Somewhat arbitrary limits to limit damage done by malicious inputs.
// Should be well above what's found in real-world files.
pub const kJBig2MaxReferredSegmentCount: i32 = 64;
pub const kJBig2MaxExportSymbols: u32 = 1 << 20;
pub const kJBig2MaxNewSymbols: u32 = 1 << 20;
pub const kJBig2MaxPatternIndex: u32 = 65535;
pub const kJBig2MaxImageSize: i32 = 65535;
