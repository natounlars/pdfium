// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

use std::io::Cursor;

#[cxx::bridge(namespace = "fxcodec::rust_png")]
mod ffi {
    pub struct PngHeaderInfo {
        pub width: u32,
        pub height: u32,
    }

    extern "Rust" {
        fn read_png_info(src: &[u8], info: &mut PngHeaderInfo) -> bool;
        fn decode_png_to_buf(src: &[u8], out_buf: &mut [u8], out_pitch: usize) -> bool;
    }
}

fn read_png_info(src: &[u8], info: &mut ffi::PngHeaderInfo) -> bool {
    if src.len() >= 24 && &src[0..8] == b"\x89PNG\r\n\x1a\n" && &src[12..16] == b"IHDR" {
        if let (Ok(w), Ok(h)) = (src[16..20].try_into(), src[20..24].try_into()) {
            info.width = u32::from_be_bytes(w);
            info.height = u32::from_be_bytes(h);
            return true;
        }
    }

    let cursor = Cursor::new(src);
    let decoder = png::Decoder::new(cursor);
    let reader = match decoder.read_info() {
        Ok(r) => r,
        Err(_) => return false,
    };
    let header = reader.info();
    info.width = header.width;
    info.height = header.height;
    true
}

fn decode_png_to_buf(src: &[u8], out_buf: &mut [u8], out_pitch: usize) -> bool {
    let cursor = Cursor::new(src);
    let mut decoder = png::Decoder::new(cursor);
    decoder.set_transformations(png::Transformations::EXPAND | png::Transformations::STRIP_16);
    let mut reader = match decoder.read_info() {
        Ok(r) => r,
        Err(_) => return false,
    };
    let buf_size = match reader.output_buffer_size() {
        Some(s) => s,
        None => return false,
    };
    let mut buf = vec![0; buf_size];
    let output_info = match reader.next_frame(&mut buf) {
        Ok(info) => info,
        Err(_) => return false,
    };
    let width = output_info.width as usize;
    let height = output_info.height as usize;
    if width == 0 || height == 0 {
        return false;
    }
    let bytes_per_pixel = output_info.line_size / width;

    for y in 0..height {
        let src_row = &buf[y * output_info.line_size..(y + 1) * output_info.line_size];
        let dst_start = y * out_pitch;
        if dst_start + width * 4 > out_buf.len() {
            return false;
        }
        let dst_slice = &mut out_buf[dst_start..dst_start + width * 4];
        if bytes_per_pixel == 4 {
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
        } else if bytes_per_pixel == 3 {
            for x in 0..width {
                let r = src_row[x * 3];
                let g = src_row[x * 3 + 1];
                let b = src_row[x * 3 + 2];
                dst_slice[x * 4] = b;
                dst_slice[x * 4 + 1] = g;
                dst_slice[x * 4 + 2] = r;
                dst_slice[x * 4 + 3] = 255;
            }
        } else if bytes_per_pixel == 2 {
            for x in 0..width {
                let g = src_row[x * 2];
                let a = src_row[x * 2 + 1];
                dst_slice[x * 4] = g;
                dst_slice[x * 4 + 1] = g;
                dst_slice[x * 4 + 2] = g;
                dst_slice[x * 4 + 3] = a;
            }
        } else if bytes_per_pixel == 1 {
            for x in 0..width {
                let g = src_row[x];
                dst_slice[x * 4] = g;
                dst_slice[x * 4 + 1] = g;
                dst_slice[x * 4 + 2] = g;
                dst_slice[x * 4 + 3] = 255;
            }
        } else {
            return false;
        }
    }
    true
}
