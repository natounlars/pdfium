// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

use image::ImageFormat;

#[cxx::bridge(namespace = "fxcodec::rust_bmp")]
mod ffi {
    pub struct BmpHeaderInfo {
        pub width: u32,
        pub height: u32,
        pub components: i32,
    }

    extern "Rust" {
        fn read_bmp_info(src: &[u8], info: &mut BmpHeaderInfo) -> bool;
        fn decode_bmp_to_buf(src: &[u8], out_buf: &mut [u8], out_pitch: usize) -> bool;
    }
}

fn read_bmp_info(src: &[u8], info: &mut ffi::BmpHeaderInfo) -> bool {
    let img = match image::load_from_memory_with_format(src, ImageFormat::Bmp) {
        Ok(i) => i,
        Err(_) => return false,
    };
    info.width = img.width();
    info.height = img.height();

    let bpp = if src.len() >= 30 {
        u16::from_le_bytes(src[28..30].try_into().unwrap_or([24, 0]))
    } else {
        24
    };
    info.components = if bpp == 32 { 4 } else { 3 };
    true
}

fn decode_bmp_to_buf(src: &[u8], out_buf: &mut [u8], out_pitch: usize) -> bool {
    let img = match image::load_from_memory_with_format(src, ImageFormat::Bmp) {
        Ok(i) => i,
        Err(_) => return false,
    };
    let bpp = if src.len() >= 30 {
        u16::from_le_bytes(src[28..30].try_into().unwrap_or([24, 0]))
    } else {
        24
    };
    let width = img.width() as usize;
    let height = img.height() as usize;
    if width == 0 || height == 0 {
        return false;
    }

    if bpp == 32 {
        let rgba = img.to_rgba8();
        let raw_pixels = rgba.as_raw();
        let row_bytes = width * 4;
        if raw_pixels.len() < height * row_bytes {
            return false;
        }

        for y in 0..height {
            let src_row = &raw_pixels[y * row_bytes..(y + 1) * row_bytes];
            let dst_start = y * out_pitch;
            if dst_start + row_bytes > out_buf.len() {
                return false;
            }
            let dst_slice = &mut out_buf[dst_start..dst_start + row_bytes];
            for x in 0..width {
                let r = src_row[x * 4];
                let g = src_row[x * 4 + 1];
                let b = src_row[x * 4 + 2];
                let a = src_row[x * 4 + 3];
                dst_slice[x * 4] = b;
                dst_slice[x * 4 + 1] = g;
                dst_slice[x * 4 + 2] = r;
                dst_slice[x * 4 + 3] = a;
            }
        }
    } else {
        let rgb = img.to_rgb8();
        let raw_pixels = rgb.as_raw();
        let row_bytes = width * 3;
        if raw_pixels.len() < height * row_bytes {
            return false;
        }

        for y in 0..height {
            let src_row = &raw_pixels[y * row_bytes..(y + 1) * row_bytes];
            let dst_start = y * out_pitch;
            if dst_start + row_bytes > out_buf.len() {
                return false;
            }
            let dst_slice = &mut out_buf[dst_start..dst_start + row_bytes];
            for x in 0..width {
                let r = src_row[x * 3];
                let g = src_row[x * 3 + 1];
                let b = src_row[x * 3 + 2];
                dst_slice[x * 3] = b;
                dst_slice[x * 3 + 1] = g;
                dst_slice[x * 3 + 2] = r;
            }
        }
    }
    true
}
