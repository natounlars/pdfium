// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

use jbig2_decoder::{Decoder, Limits};

#[cxx::bridge(namespace = "fxcodec::rust_jbig2")]
mod ffi {
    extern "Rust" {
        fn decode(
            src: &[u8],
            globals: &[u8],
            width: u32,
            height: u32,
            pitch: usize,
            dest: &mut [u8],
            reject_large_regions_when_fuzzing: bool,
        ) -> bool;
    }
}

fn decode(
    src: &[u8],
    globals: &[u8],
    width: u32,
    height: u32,
    pitch: usize,
    dest: &mut [u8],
    reject_large_regions_when_fuzzing: bool,
) -> bool {
    let row_bytes = (width as usize).div_ceil(8);
    if width == 0
        || height == 0
        || pitch < row_bytes
        || pitch.checked_mul(height as usize) != Some(dest.len())
    {
        return false;
    }

    let mut limits = Limits::default();
    limits.max_pages = 1;
    if reject_large_regions_when_fuzzing {
        limits.max_width = 4096;
        limits.max_height = 4096;
        limits.max_pixels_per_page = 4096 * 4096;
    }
    let decoder = Decoder::new(limits);
    let mut context = decoder.context();
    let result = if globals.is_empty() {
        context.decode_embedded(src)
    } else {
        context
            .parse_globals(globals)
            .and_then(|globals| context.decode_embedded_with_globals(src, &globals))
    };
    let Ok(document) = result else {
        return false;
    };
    let [page] = document.pages() else {
        return false;
    };
    let bitmap = page.bitmap();
    let copy_width = width.min(bitmap.width()) as usize;
    let copy_height = height.min(bitmap.height()) as usize;
    if copy_width == 0 || copy_height == 0 {
        return false;
    }
    let copy_bytes = copy_width.div_ceil(8);

    // Clip to the PDF canvas and leave uncovered pixels and padding white.
    // JBIG2 stores black as 1; PDFium expects black as 0.
    dest.fill(0xff);
    for (out, input) in dest
        .chunks_exact_mut(pitch)
        .take(copy_height)
        .zip(bitmap.bytes().chunks_exact(bitmap.stride()))
    {
        for (out_byte, input_byte) in out[..copy_bytes].iter_mut().zip(input) {
            *out_byte = !input_byte;
        }
        if copy_width % 8 != 0 {
            out[copy_bytes - 1] |= (1 << (8 - copy_width % 8)) - 1;
        }
    }
    true
}
