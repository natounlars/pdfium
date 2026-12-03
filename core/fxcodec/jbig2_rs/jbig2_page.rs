// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#[derive(Clone, Copy, Default)]
pub struct JBig2PageInfo {
    pub width_: u32,
    pub height_: u32,
    pub resolution_x_: u32,
    pub resolution_y_: u32,
    // Page segment flags, bit 2.
    pub default_pixel_value_: bool,
    pub is_striped_: bool,
    pub max_stripe_size_: u16,
}
