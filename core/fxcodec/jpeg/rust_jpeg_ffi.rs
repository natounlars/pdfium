// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

use zune_jpeg::zune_core::bytestream::ZCursor;
use zune_jpeg::zune_core::colorspace::ColorSpace;
use zune_jpeg::JpegDecoder;

#[cxx::bridge(namespace = "fxcodec::rust_jpeg")]
mod ffi {
    pub struct JpegHeaderInfo {
        pub width: u32,
        pub height: u32,
        pub num_components: i32,
        pub bits_per_component: i32,
        pub color_transform: bool,
    }

    extern "Rust" {
        fn read_jpeg_info(src: &[u8], info: &mut JpegHeaderInfo) -> bool;
        fn decode_jpeg_to_buf(src: &[u8], out_buf: &mut [u8], out_pitch: usize) -> bool;
    }
}

fn read_jpeg_info(src: &[u8], info: &mut ffi::JpegHeaderInfo) -> bool {
    let cursor = ZCursor::new(src);
    let mut decoder = JpegDecoder::new(cursor);
    if decoder.decode_headers().is_err() {
        return false;
    }
    let img_info = match decoder.info() {
        Some(i) => i,
        None => return false,
    };
    info.width = img_info.width as u32;
    info.height = img_info.height as u32;
    info.num_components = img_info.components as i32;
    info.bits_per_component = 8;
    info.color_transform = match decoder.input_colorspace() {
        Some(ColorSpace::CMYK) | Some(ColorSpace::Luma) => false,
        _ => true,
    };
    true
}

fn decode_jpeg_to_buf(src: &[u8], out_buf: &mut [u8], out_pitch: usize) -> bool {
    let cursor = ZCursor::new(src);
    let mut decoder = JpegDecoder::new(cursor);
    if decoder.decode_headers().is_err() {
        return false;
    }

    let pixels = match decoder.decode() {
        Ok(p) => p,
        Err(_) => return false,
    };
    let img_info = match decoder.info() {
        Some(i) => i,
        None => return false,
    };
    let output_colorspace = match decoder.output_colorspace() {
        Some(cs) => cs,
        None => return false,
    };
    let width = img_info.width as usize;
    let height = img_info.height as usize;
    let num_comps = output_colorspace.num_components();
    let row_len = width * num_comps;

    if pixels.len() < height * row_len {
        return false;
    }

    for y in 0..height {
        let src_row = &pixels[y * row_len..(y + 1) * row_len];
        let dst_start = y * out_pitch;
        if dst_start + row_len > out_buf.len() {
            return false;
        }
        out_buf[dst_start..dst_start + row_len].copy_from_slice(src_row);
    }
    true
}
