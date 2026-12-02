// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

use jpeg2000_decoder::jp2::{self, BoxType, ColorMethod, ColorSpecification};
use jpeg2000_decoder::{
    codestream, convert_jp2_color, decode_codestream_selected_compact, decode_jp2_selected_compact,
    decode_jph_selected, decode_jpx_codestream_selected, decode_pdf_compatible_compact,
    ChannelAssociation, ChannelDefinition, ChannelType, CompactComponent, CompactImage,
    DecodeError, DecodeOptions, DecodeSelection, DecodedImageOutput, MalformedKind, ResourceLimits,
    TypedImage, TypedSamples,
};

#[cxx::bridge(namespace = "fxcodec::rust_jpx")]
mod ffi {
    enum ColorSpace {
        Unknown,
        Gray,
        Rgb,
        Sycc,
        Cmyk,
    }

    struct ImageInfo {
        width: u32,
        height: u32,
        channels: u32,
        colorspace: ColorSpace,
    }

    extern "Rust" {
        type Decoder;
        fn create() -> Box<Decoder>;
        fn inspect(self: &mut Decoder, src: &[u8], strict: bool) -> bool;
        fn decode(self: &mut Decoder, src: &[u8], discard: u8, indexed: bool, strict: bool)
            -> bool;
        fn info(self: &Decoder) -> ImageInfo;
        fn error(self: &Decoder) -> &str;
        fn write_pixels(
            self: &Decoder,
            dest: &mut [u8],
            pitch: usize,
            swap_rgb: bool,
            components: usize,
        ) -> bool;
    }
}

use ffi::{ColorSpace, ImageInfo};

enum DecodedBuffer {
    Empty,
    Compact { image: CompactImage, order: ChannelOrder },
    Wide { image: TypedImage, order: ChannelOrder },
    PlanarBytes { planes: Vec<Vec<u8>> },
}

struct ChannelOrder {
    len: usize,
    inline: [usize; 4],
    overflow: Vec<usize>,
}

impl ChannelOrder {
    fn from_iter(iter: impl ExactSizeIterator<Item = usize>) -> Self {
        let len = iter.len();
        let mut inline = [0usize; 4];
        if len <= 4 {
            for (slot, value) in inline.iter_mut().zip(iter) {
                *slot = value;
            }
            Self { len, inline, overflow: Vec::new() }
        } else {
            let overflow: Vec<usize> = iter.collect();
            for i in 0..4 {
                inline[i] = overflow[i];
            }
            Self { len, inline, overflow }
        }
    }

    fn as_slice(&self) -> &[usize] {
        if self.len <= 4 {
            &self.inline[..self.len]
        } else {
            &self.overflow
        }
    }

    fn first(&self) -> Option<usize> {
        if self.len > 0 {
            Some(self.inline[0])
        } else {
            None
        }
    }
}

struct CachedContainer {
    color_method: ColorMethod,
    brand: BoxType,
    is_jp2_compatible: bool,
    is_jpx_compatible: bool,
    codestream_count: usize,
    src_len: usize,
}

struct Decoder {
    info: ImageInfo,
    decoded: DecodedBuffer,
    error: String,
    cached_container: Option<CachedContainer>,
}

fn create() -> Box<Decoder> {
    Box::new(Decoder {
        info: ImageInfo { width: 0, height: 0, channels: 0, colorspace: ColorSpace::Unknown },
        decoded: DecodedBuffer::Empty,
        error: String::new(),
        cached_container: None,
    })
}

fn is_boxed(src: &[u8]) -> bool {
    src.starts_with(b"\x00\x00\x00\x0cjP  \x0d\x0a\x87\x0a")
}

#[inline(always)]
fn sample_to_byte(value: i128, precision: u8, signed: bool) -> u8 {
    let value = if signed { value + (1i128 << (precision - 1)) } else { value };
    let rounded = if precision <= 8 {
        value << (8 - precision)
    } else {
        (value + (1i128 << (precision - 9))) >> (precision - 8)
    };
    rounded.clamp(0, 255) as u8
}

#[inline(always)]
fn sample_i32_to_byte(value: i32, precision: u8, signed: bool) -> u8 {
    let value =
        if signed { i64::from(value) + (1i64 << (precision - 1)) } else { i64::from(value) };
    let rounded = if precision < 8 {
        value << (8 - precision)
    } else if precision == 8 {
        value
    } else {
        (value + (1i64 << (precision - 9))) >> (precision - 8)
    };
    rounded.clamp(0, 255) as u8
}

fn ordered_indices_from_defs<'a, F>(count: usize, defs_at: F) -> ChannelOrder
where
    F: Fn(usize) -> &'a [ChannelDefinition],
{
    let mut has_defs = false;
    for i in 0..count {
        if !defs_at(i).is_empty() {
            has_defs = true;
            break;
        }
    }
    if !has_defs {
        return ChannelOrder::from_iter(0..count);
    }
    let mut colors: Vec<(u16, usize)> = Vec::new();
    let mut implicit_colors: Vec<usize> = Vec::new();
    let mut alphas: Vec<usize> = Vec::new();
    let mut others: Vec<usize> = Vec::new();
    for index in 0..count {
        let defs = defs_at(index);
        if defs.is_empty() {
            implicit_colors.push(index);
            continue;
        }
        let mut color_assoc: Option<u16> = None;
        let mut is_alpha = false;
        for def in defs {
            match (def.channel_type(), def.association()) {
                (ChannelType::Color, ChannelAssociation::Color(assoc)) if assoc >= 1 => {
                    color_assoc = Some(color_assoc.map_or(assoc, |cur| cur.min(assoc)));
                }
                (
                    ChannelType::Color,
                    ChannelAssociation::WholeImage | ChannelAssociation::Unassociated,
                ) => {
                    color_assoc = Some(color_assoc.unwrap_or(u16::MAX));
                }
                (ChannelType::Opacity | ChannelType::PremultipliedOpacity, _) => {
                    is_alpha = true;
                }
                _ => {}
            }
        }
        if let Some(assoc) = color_assoc {
            colors.push((assoc, index));
        } else if is_alpha {
            alphas.push(index);
        } else {
            others.push(index);
        }
    }
    colors.sort_by_key(|&(assoc, index)| (assoc, index));
    let mut ordered = Vec::with_capacity(count);
    ordered.extend(colors.into_iter().map(|(_, index)| index));
    ordered.extend(implicit_colors);
    ordered.extend(alphas);
    ordered.extend(others);
    ChannelOrder::from_iter(ordered.into_iter())
}

fn is_sycc_subsampled_layout(
    c0: codestream::ComponentInfo,
    c1: codestream::ComponentInfo,
    c2: codestream::ComponentInfo,
) -> bool {
    let is_420 = c0.x_subsampling == 1
        && c0.y_subsampling == 1
        && c1.x_subsampling == 2
        && c1.y_subsampling == 2
        && c2.x_subsampling == 2
        && c2.y_subsampling == 2;
    let is_422 = c0.x_subsampling == 1
        && c0.y_subsampling == 1
        && c1.x_subsampling == 2
        && c1.y_subsampling == 1
        && c2.x_subsampling == 2
        && c2.y_subsampling == 1;
    is_420 || is_422
}

#[inline(always)]
fn sycc_to_rgb_u8(offset: i32, upb: i32, prec: u8, y: i32, cb: i32, cr: i32) -> (u8, u8, u8) {
    let cbf = (cb - offset) as f32;
    let crf = (cr - offset) as f32;
    let r = (y + (1.402_f32 * crf) as i32).clamp(0, upb);
    let g = (y - (0.344_f32 * cbf + 0.714_f32 * crf) as i32).clamp(0, upb);
    let b = (y + (1.772_f32 * cbf) as i32).clamp(0, upb);
    if prec == 8 {
        (r as u8, g as u8, b as u8)
    } else {
        (
            sample_i32_to_byte(r, prec, false),
            sample_i32_to_byte(g, prec, false),
            sample_i32_to_byte(b, prec, false),
        )
    }
}

fn alloc_plane_bytes(area: usize) -> Result<Vec<u8>, String> {
    let mut v = Vec::new();
    v.try_reserve_exact(area).map_err(|e| e.to_string())?;
    Ok(v)
}

fn convert_compact_sycc_to_rgb(
    image: &CompactImage,
    order: &ChannelOrder,
) -> Result<(ImageInfo, DecodedBuffer), String> {
    let ord = order.as_slice();
    if ord.len() < 3 {
        return Err("sYCC image requires at least 3 components".into());
    }
    let cy = &image.components()[ord[0]];
    let ccb = &image.components()[ord[1]];
    let ccr = &image.components()[ord[2]];
    let (yw, yh) = (cy.width() as usize, cy.height() as usize);
    let (cbw, cbh) = (ccb.width() as usize, ccb.height() as usize);
    let (crw, crh) = (ccr.width() as usize, ccr.height() as usize);
    let prec = cy.info().precision;
    if prec == 0 || prec > 30 || yw == 0 || yh == 0 {
        return Err("unsupported sYCC precision or geometry".into());
    }
    let area = yw.checked_mul(yh).ok_or("sYCC image size overflow")?;
    let ys = cy.samples();
    let cbs = ccb.samples();
    let crs = ccr.samples();
    if ys.len() != area || cbs.len() != cbw * cbh || crs.len() != crw * crh {
        return Err("unexpected sYCC sample count".into());
    }
    let offset = 1i32 << (prec - 1);
    let upb = (1i32 << prec) - 1;
    let mut r_plane = alloc_plane_bytes(area)?;
    let mut g_plane = alloc_plane_bytes(area)?;
    let mut b_plane = alloc_plane_bytes(area)?;

    if cbw == yw && cbh == yh && crw == yw && crh == yh {
        // 4:4:4
        for i in 0..area {
            let (r, g, b) = sycc_to_rgb_u8(offset, upb, prec, ys[i], cbs[i], crs[i]);
            r_plane.push(r);
            g_plane.push(g);
            b_plane.push(b);
        }
    } else if cbw == yw.div_ceil(2) && crw == cbw && cbh == yh && crh == yh {
        // 4:2:2
        for row in 0..yh {
            let y_row = &ys[row * yw..(row + 1) * yw];
            let cb_row = &cbs[row * cbw..(row + 1) * cbw];
            let cr_row = &crs[row * crw..(row + 1) * crw];
            for col in 0..yw {
                let cx = col >> 1;
                let (r, g, b) =
                    sycc_to_rgb_u8(offset, upb, prec, y_row[col], cb_row[cx], cr_row[cx]);
                r_plane.push(r);
                g_plane.push(g);
                b_plane.push(b);
            }
        }
    } else if cbw == yw.div_ceil(2) && crw == cbw && cbh == yh.div_ceil(2) && crh == cbh {
        // 4:2:0
        for row in 0..yh {
            let cy_idx = row >> 1;
            let y_row = &ys[row * yw..(row + 1) * yw];
            let cb_row = &cbs[cy_idx * cbw..(cy_idx + 1) * cbw];
            let cr_row = &crs[cy_idx * crw..(cy_idx + 1) * crw];
            for col in 0..yw {
                let cx = col >> 1;
                let (r, g, b) =
                    sycc_to_rgb_u8(offset, upb, prec, y_row[col], cb_row[cx], cr_row[cx]);
                r_plane.push(r);
                g_plane.push(g);
                b_plane.push(b);
            }
        }
    } else {
        return Err("unsupported sYCC subsampling dimensions".into());
    }

    let mut planes = Vec::with_capacity(ord.len());
    planes.push(r_plane);
    planes.push(g_plane);
    planes.push(b_plane);
    for &idx in &ord[3..] {
        let extra = &image.components()[idx];
        if extra.width() as usize != yw || extra.height() as usize != yh {
            return Err("unsupported sYCC extra component geometry".into());
        }
        let info = extra.info();
        let mut plane = alloc_plane_bytes(area)?;
        if info.precision == 8 && !info.signed {
            plane.extend(extra.samples().iter().map(|&v| v as u8));
        } else {
            plane.extend(
                extra.samples().iter().map(|&v| sample_i32_to_byte(v, info.precision, info.signed)),
            );
        }
        planes.push(plane);
    }

    Ok((
        ImageInfo {
            width: cy.width(),
            height: cy.height(),
            channels: planes.len() as u32,
            colorspace: ColorSpace::Rgb,
        },
        DecodedBuffer::PlanarBytes { planes },
    ))
}

fn convert_wide_sycc_to_rgb(
    image: &TypedImage,
    color: &ColorSpecification,
    options: &DecodeOptions,
) -> Result<(ImageInfo, DecodedBuffer), String> {
    let rgb = convert_jp2_color(image, color, options.limits()).map_err(|e| format!("{e:?}"))?;
    let area = (rgb.width() as usize)
        .checked_mul(rgb.height() as usize)
        .ok_or("JPX image size overflow")?;
    let mut planes = Vec::with_capacity(rgb.channels().len());
    for channel in rgb.channels() {
        if channel.samples().len() != area {
            return Err("unexpected JPX converted sample count".into());
        }
        let mut plane = alloc_plane_bytes(area)?;
        plane.extend(
            channel.samples().iter().map(|&v| sample_to_byte(v.into(), rgb.precision(), false)),
        );
        planes.push(plane);
    }
    Ok((
        ImageInfo {
            width: rgb.width(),
            height: rgb.height(),
            channels: planes.len() as u32,
            colorspace: ColorSpace::Rgb,
        },
        DecodedBuffer::PlanarBytes { planes },
    ))
}

fn validate_compact(image: &CompactImage, order: &ChannelOrder) -> Result<(u32, u32), String> {
    let Some(first_index) = order.first() else {
        return Err("JPX image has no components".into());
    };
    let comps = image.components();
    let width = comps[first_index].width();
    let height = comps[first_index].height();
    let area = (width as usize).checked_mul(height as usize).ok_or("JPX image size overflow")?;
    for &index in order.as_slice() {
        let c = &comps[index];
        let info = c.info();
        if c.width() != width || c.height() != height || !(1..=31).contains(&info.precision) {
            return Err("unsupported JPX component geometry or precision".into());
        }
        if c.samples().len() != area {
            return Err("unexpected JPX component sample count".into());
        }
    }
    Ok((width, height))
}

fn validate_wide(image: &TypedImage, order: &ChannelOrder) -> Result<(u32, u32), String> {
    let Some(first_index) = order.first() else {
        return Err("JPX image has no components".into());
    };
    let comps = image.components();
    let width = comps[first_index].width();
    let height = comps[first_index].height();
    let area = (width as usize).checked_mul(height as usize).ok_or("JPX image size overflow")?;
    for &index in order.as_slice() {
        let c = &comps[index];
        let info = c.info();
        if c.width() != width || c.height() != height || !(1..=64).contains(&info.precision) {
            return Err("unsupported JPX component geometry or precision".into());
        }
        let len = match c.samples() {
            TypedSamples::Signed(v) => v.len(),
            TypedSamples::Unsigned(v) => v.len(),
        };
        if len != area {
            return Err("unexpected JPX component sample count".into());
        }
    }
    Ok((width, height))
}

#[inline(always)]
fn write_row_u8_1ch_from_i32(dst: &mut [u8], src: &[i32]) {
    let mut d_chunks = dst.chunks_exact_mut(16);
    let mut s_chunks = src.chunks_exact(16);
    for (d, s) in d_chunks.by_ref().zip(s_chunks.by_ref()) {
        let d: &mut [u8; 16] = d.try_into().unwrap();
        let s: &[i32; 16] = s.try_into().unwrap();
        for i in 0..16 {
            d[i] = s[i] as u8;
        }
    }
    for (d, &s) in d_chunks.into_remainder().iter_mut().zip(s_chunks.remainder()) {
        *d = s as u8;
    }
}

#[inline(always)]
fn write_row_u8_3ch_from_i32(dst: &mut [u8], s0: &[i32], s1: &[i32], s2: &[i32]) {
    let mut d_chunks = dst.chunks_exact_mut(48);
    let mut c0 = s0.chunks_exact(16);
    let mut c1 = s1.chunks_exact(16);
    let mut c2 = s2.chunks_exact(16);
    for (((d, p0), p1), p2) in d_chunks.by_ref().zip(c0.by_ref()).zip(c1.by_ref()).zip(c2.by_ref())
    {
        let d: &mut [u8; 48] = d.try_into().unwrap();
        let p0: &[i32; 16] = p0.try_into().unwrap();
        let p1: &[i32; 16] = p1.try_into().unwrap();
        let p2: &[i32; 16] = p2.try_into().unwrap();
        for i in 0..16 {
            d[3 * i] = p0[i] as u8;
            d[3 * i + 1] = p1[i] as u8;
            d[3 * i + 2] = p2[i] as u8;
        }
    }
    let rem_d = d_chunks.into_remainder();
    let r0 = c0.remainder();
    let r1 = c1.remainder();
    let r2 = c2.remainder();
    for i in 0..r0.len() {
        rem_d[3 * i] = r0[i] as u8;
        rem_d[3 * i + 1] = r1[i] as u8;
        rem_d[3 * i + 2] = r2[i] as u8;
    }
}

#[inline(always)]
fn write_row_u8_4ch_from_i32(dst: &mut [u8], s0: &[i32], s1: &[i32], s2: &[i32], s3: &[i32]) {
    let mut d_chunks = dst.chunks_exact_mut(64);
    let mut c0 = s0.chunks_exact(16);
    let mut c1 = s1.chunks_exact(16);
    let mut c2 = s2.chunks_exact(16);
    let mut c3 = s3.chunks_exact(16);
    for ((((d, p0), p1), p2), p3) in
        d_chunks.by_ref().zip(c0.by_ref()).zip(c1.by_ref()).zip(c2.by_ref()).zip(c3.by_ref())
    {
        let d: &mut [u8; 64] = d.try_into().unwrap();
        let p0: &[i32; 16] = p0.try_into().unwrap();
        let p1: &[i32; 16] = p1.try_into().unwrap();
        let p2: &[i32; 16] = p2.try_into().unwrap();
        let p3: &[i32; 16] = p3.try_into().unwrap();
        for i in 0..16 {
            d[4 * i] = p0[i] as u8;
            d[4 * i + 1] = p1[i] as u8;
            d[4 * i + 2] = p2[i] as u8;
            d[4 * i + 3] = p3[i] as u8;
        }
    }
    let rem_d = d_chunks.into_remainder();
    let r0 = c0.remainder();
    let r1 = c1.remainder();
    let r2 = c2.remainder();
    let r3 = c3.remainder();
    for i in 0..r0.len() {
        rem_d[4 * i] = r0[i] as u8;
        rem_d[4 * i + 1] = r1[i] as u8;
        rem_d[4 * i + 2] = r2[i] as u8;
        rem_d[4 * i + 3] = r3[i] as u8;
    }
}

#[inline(always)]
fn write_row_u8_3ch_from_u8(dst: &mut [u8], s0: &[u8], s1: &[u8], s2: &[u8]) {
    let mut d_chunks = dst.chunks_exact_mut(48);
    let mut c0 = s0.chunks_exact(16);
    let mut c1 = s1.chunks_exact(16);
    let mut c2 = s2.chunks_exact(16);
    for (((d, p0), p1), p2) in d_chunks.by_ref().zip(c0.by_ref()).zip(c1.by_ref()).zip(c2.by_ref())
    {
        let d: &mut [u8; 48] = d.try_into().unwrap();
        let p0: &[u8; 16] = p0.try_into().unwrap();
        let p1: &[u8; 16] = p1.try_into().unwrap();
        let p2: &[u8; 16] = p2.try_into().unwrap();
        for i in 0..16 {
            d[3 * i] = p0[i];
            d[3 * i + 1] = p1[i];
            d[3 * i + 2] = p2[i];
        }
    }
    let rem_d = d_chunks.into_remainder();
    let r0 = c0.remainder();
    let r1 = c1.remainder();
    let r2 = c2.remainder();
    for i in 0..r0.len() {
        rem_d[3 * i] = r0[i];
        rem_d[3 * i + 1] = r1[i];
        rem_d[3 * i + 2] = r2[i];
    }
}

#[inline(always)]
fn write_row_u8_4ch_from_u8(dst: &mut [u8], s0: &[u8], s1: &[u8], s2: &[u8], s3: &[u8]) {
    let mut d_chunks = dst.chunks_exact_mut(64);
    let mut c0 = s0.chunks_exact(16);
    let mut c1 = s1.chunks_exact(16);
    let mut c2 = s2.chunks_exact(16);
    let mut c3 = s3.chunks_exact(16);
    for ((((d, p0), p1), p2), p3) in
        d_chunks.by_ref().zip(c0.by_ref()).zip(c1.by_ref()).zip(c2.by_ref()).zip(c3.by_ref())
    {
        let d: &mut [u8; 64] = d.try_into().unwrap();
        let p0: &[u8; 16] = p0.try_into().unwrap();
        let p1: &[u8; 16] = p1.try_into().unwrap();
        let p2: &[u8; 16] = p2.try_into().unwrap();
        let p3: &[u8; 16] = p3.try_into().unwrap();
        for i in 0..16 {
            d[4 * i] = p0[i];
            d[4 * i + 1] = p1[i];
            d[4 * i + 2] = p2[i];
            d[4 * i + 3] = p3[i];
        }
    }
    let rem_d = d_chunks.into_remainder();
    let r0 = c0.remainder();
    let r1 = c1.remainder();
    let r2 = c2.remainder();
    let r3 = c3.remainder();
    for i in 0..r0.len() {
        rem_d[4 * i] = r0[i];
        rem_d[4 * i + 1] = r1[i];
        rem_d[4 * i + 2] = r2[i];
        rem_d[4 * i + 3] = r3[i];
    }
}

fn write_compact_pixels(
    image: &CompactImage,
    order: &ChannelOrder,
    dest: &mut [u8],
    width: usize,
    height: usize,
    pitch: usize,
    row_bytes: usize,
    swap_rgb: bool,
    count: usize,
) -> bool {
    let ord = order.as_slice();
    let comps = image.components();
    if count > ord.len() {
        return false;
    }
    let get_comp = |i: usize| -> &CompactComponent {
        let ch = if swap_rgb && (i == 0 || i == 2) { 2 - i } else { i };
        &comps[ord[ch]]
    };

    let all_u8 = (0..count).all(|i| {
        let info = get_comp(i).info();
        info.precision == 8 && !info.signed
    });
    let pad = pitch > row_bytes;

    if all_u8 && count == 1 {
        let s0 = get_comp(0).samples();
        for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
            let start = y * width;
            write_row_u8_1ch_from_i32(&mut row[..row_bytes], &s0[start..start + width]);
            if pad {
                row[row_bytes..pitch].fill(0xff);
            }
        }
        return true;
    }
    if all_u8 && count == 3 {
        let s0 = get_comp(0).samples();
        let s1 = get_comp(1).samples();
        let s2 = get_comp(2).samples();
        for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
            let start = y * width;
            let end = start + width;
            write_row_u8_3ch_from_i32(
                &mut row[..row_bytes],
                &s0[start..end],
                &s1[start..end],
                &s2[start..end],
            );
            if pad {
                row[row_bytes..pitch].fill(0xff);
            }
        }
        return true;
    }
    if all_u8 && count == 4 {
        let s0 = get_comp(0).samples();
        let s1 = get_comp(1).samples();
        let s2 = get_comp(2).samples();
        let s3 = get_comp(3).samples();
        for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
            let start = y * width;
            let end = start + width;
            write_row_u8_4ch_from_i32(
                &mut row[..row_bytes],
                &s0[start..end],
                &s1[start..end],
                &s2[start..end],
                &s3[start..end],
            );
            if pad {
                row[row_bytes..pitch].fill(0xff);
            }
        }
        return true;
    }

    // General compact i32 path (non-8-bit, signed, or count == 2 / >4).
    if pad {
        for row in dest.chunks_exact_mut(pitch) {
            row[row_bytes..pitch].fill(0xff);
        }
    }
    for i in 0..count {
        let comp = get_comp(i);
        let info = comp.info();
        let src = comp.samples();
        let prec = info.precision;
        let signed = info.signed;
        for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
            let srow = &src[y * width..(y + 1) * width];
            let drow = &mut row[..row_bytes];
            for (x, &v) in srow.iter().enumerate() {
                drow[x * count + i] = sample_i32_to_byte(v, prec, signed);
            }
        }
    }
    let _ = height;
    true
}

fn write_planar_byte_pixels(
    planes: &[Vec<u8>],
    dest: &mut [u8],
    width: usize,
    pitch: usize,
    row_bytes: usize,
    swap_rgb: bool,
    count: usize,
) -> bool {
    if count > planes.len() {
        return false;
    }
    let get_plane = |i: usize| -> &[u8] {
        let ch = if swap_rgb && (i == 0 || i == 2) { 2 - i } else { i };
        &planes[ch]
    };
    let pad = pitch > row_bytes;
    if count == 1 {
        let s0 = get_plane(0);
        for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
            let start = y * width;
            row[..row_bytes].copy_from_slice(&s0[start..start + width]);
            if pad {
                row[row_bytes..pitch].fill(0xff);
            }
        }
        return true;
    }
    if count == 3 {
        let s0 = get_plane(0);
        let s1 = get_plane(1);
        let s2 = get_plane(2);
        for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
            let start = y * width;
            let end = start + width;
            write_row_u8_3ch_from_u8(
                &mut row[..row_bytes],
                &s0[start..end],
                &s1[start..end],
                &s2[start..end],
            );
            if pad {
                row[row_bytes..pitch].fill(0xff);
            }
        }
        return true;
    }
    if count == 4 {
        let s0 = get_plane(0);
        let s1 = get_plane(1);
        let s2 = get_plane(2);
        let s3 = get_plane(3);
        for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
            let start = y * width;
            let end = start + width;
            write_row_u8_4ch_from_u8(
                &mut row[..row_bytes],
                &s0[start..end],
                &s1[start..end],
                &s2[start..end],
                &s3[start..end],
            );
            if pad {
                row[row_bytes..pitch].fill(0xff);
            }
        }
        return true;
    }
    if pad {
        for row in dest.chunks_exact_mut(pitch) {
            row[row_bytes..pitch].fill(0xff);
        }
    }
    for i in 0..count {
        let src = get_plane(i);
        for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
            let srow = &src[y * width..(y + 1) * width];
            let drow = &mut row[..row_bytes];
            for (x, &v) in srow.iter().enumerate() {
                drow[x * count + i] = v;
            }
        }
    }
    true
}

fn write_wide_pixels(
    image: &TypedImage,
    order: &ChannelOrder,
    dest: &mut [u8],
    width: usize,
    pitch: usize,
    row_bytes: usize,
    swap_rgb: bool,
    count: usize,
) -> bool {
    let ord = order.as_slice();
    let comps = image.components();
    if count > ord.len() {
        return false;
    }
    if pitch > row_bytes {
        for row in dest.chunks_exact_mut(pitch) {
            row[row_bytes..pitch].fill(0xff);
        }
    }
    for i in 0..count {
        let ch = if swap_rgb && (i == 0 || i == 2) { 2 - i } else { i };
        let comp = &comps[ord[ch]];
        let prec = comp.info().precision;
        match comp.samples() {
            TypedSamples::Signed(src) => {
                for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
                    let srow = &src[y * width..(y + 1) * width];
                    let drow = &mut row[..row_bytes];
                    for (x, &v) in srow.iter().enumerate() {
                        drow[x * count + i] = sample_to_byte(v.into(), prec, true);
                    }
                }
            }
            TypedSamples::Unsigned(src) => {
                for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
                    let srow = &src[y * width..(y + 1) * width];
                    let drow = &mut row[..row_bytes];
                    for (x, &v) in srow.iter().enumerate() {
                        drow[x * count + i] = sample_to_byte(v.into(), prec, false);
                    }
                }
            }
        }
    }
    true
}

fn parse_container_lenient<'a>(
    src: &'a [u8],
    options: &DecodeOptions,
) -> Result<jp2::Jp2File<'a>, String> {
    let error = |e| format!("{e:?}");
    match jp2::parse(src, options.limits()) {
        Ok(file) => Ok(file),
        Err(DecodeError::MalformedInput {
            offset,
            kind: MalformedKind::InvalidBoxLength | MalformedKind::TrailingData,
        }) => {
            jpeg2000_decoder::inspect_pdf_compatible(src, options).map_err(error)?;
            let offset = usize::try_from(offset).map_err(|_| "invalid JP2 offset".to_string())?;
            let (prefix, suffix) =
                src.split_at_checked(offset).ok_or_else(|| "invalid JP2 offset".to_string())?;
            if !prefix.ends_with(&[0xff, 0xd9]) || !matches!(suffix, b"\r" | b"\n" | b"\r\n") {
                return Err("unsupported JP2 trailing bytes".into());
            }
            jp2::parse(prefix, options.limits()).map_err(error)
        }
        Err(err) => Err(error(err)),
    }
}

impl Decoder {
    fn info(&self) -> ImageInfo {
        ImageInfo { ..self.info }
    }

    fn error(&self) -> &str {
        &self.error
    }

    fn inspect(&mut self, src: &[u8], strict: bool) -> bool {
        let options = DecodeOptions::default();
        self.cached_container = None;
        let result = if !strict {
            jpeg2000_decoder::inspect_pdf_compatible(src, &options).inspect(|_| {
                if is_boxed(src) {
                    if let Ok(file) = parse_container_lenient(src, &options) {
                        self.cached_container = Some(CachedContainer {
                            color_method: file.header.color.method,
                            brand: file.file_type.brand,
                            is_jp2_compatible: file
                                .file_type
                                .is_compatible_with(BoxType::JP2_BRAND),
                            is_jpx_compatible: file.file_type.is_jpx_compatible(),
                            codestream_count: file.codestream_count(),
                            src_len: src.len(),
                        });
                    }
                }
            })
        } else if is_boxed(src) {
            jp2::parse(src, options.limits()).and_then(|file| {
                let cached = CachedContainer {
                    color_method: file.header.color.method,
                    brand: file.file_type.brand,
                    is_jp2_compatible: file.file_type.is_compatible_with(BoxType::JP2_BRAND),
                    is_jpx_compatible: file.file_type.is_jpx_compatible(),
                    codestream_count: file.codestream_count(),
                    src_len: src.len(),
                };
                let parsed = codestream::parse(file.codestream(0)?.data(), options.limits())?;
                self.cached_container = Some(cached);
                Ok(parsed)
            })
        } else {
            codestream::parse(src, options.limits())
        };
        match result {
            Ok(info) => {
                let size = info.image_size;
                let (width, height) = match size.component(0) {
                    Ok(c0) if c0.x_subsampling > 0 && c0.y_subsampling > 0 => {
                        let dx = u32::from(c0.x_subsampling);
                        let dy = u32::from(c0.y_subsampling);
                        let x1 = size.x_origin.saturating_add(size.width);
                        let y1 = size.y_origin.saturating_add(size.height);
                        (
                            x1.div_ceil(dx).saturating_sub(size.x_origin.div_ceil(dx)),
                            y1.div_ceil(dy).saturating_sub(size.y_origin.div_ceil(dy)),
                        )
                    }
                    _ => (size.width, size.height),
                };
                self.info.width = width;
                self.info.height = height;
                self.info.channels = size.components.into();
                true
            }
            Err(error) => {
                self.error = format!("{error:?}");
                false
            }
        }
    }

    fn decode(&mut self, src: &[u8], discard: u8, indexed: bool, strict: bool) -> bool {
        match decode_image(src, discard, indexed, strict, self.cached_container.as_ref()) {
            Ok((info, decoded)) => {
                self.info = info;
                self.decoded = decoded;
                true
            }
            Err(error) => {
                self.error = error;
                self.decoded = DecodedBuffer::Empty;
                false
            }
        }
    }

    fn write_pixels(
        &self,
        dest: &mut [u8],
        pitch: usize,
        swap_rgb: bool,
        components: usize,
    ) -> bool {
        let channels = self.info.channels as usize;
        let count = if components == 3 && channels == 4 { 4 } else { components };
        let (width, height) = (self.info.width as usize, self.info.height as usize);
        let (Some(row_bytes), Some(area), Some(output_size)) =
            (width.checked_mul(count), width.checked_mul(height), pitch.checked_mul(height))
        else {
            return false;
        };
        if count == 0
            || count > channels
            || (swap_rgb && count < 3)
            || row_bytes > pitch
            || output_size > dest.len()
            || area == 0
        {
            return false;
        }
        let dest = &mut dest[..output_size];
        match &self.decoded {
            DecodedBuffer::Empty => false,
            DecodedBuffer::Compact { image, order } => write_compact_pixels(
                image, order, dest, width, height, pitch, row_bytes, swap_rgb, count,
            ),
            DecodedBuffer::PlanarBytes { planes } => {
                write_planar_byte_pixels(planes, dest, width, pitch, row_bytes, swap_rgb, count)
            }
            DecodedBuffer::Wide { image, order } => {
                write_wide_pixels(image, order, dest, width, pitch, row_bytes, swap_rgb, count)
            }
        }
    }
}

fn decode_image(
    src: &[u8],
    discard: u8,
    indexed: bool,
    strict: bool,
    cached: Option<&CachedContainer>,
) -> Result<(ImageInfo, DecodedBuffer), String> {
    let error = |e| format!("{e:?}");
    let limits =
        ResourceLimits::default().with_maximum_decoded_bytes(256 * 1024 * 1024).map_err(error)?;
    let options = DecodeOptions::new(limits);
    let selection = DecodeSelection::default().with_discard_levels(discard);
    let boxed = is_boxed(src);
    let cached = cached.filter(|c| boxed && c.src_len == src.len());
    let (color_method, output) = if !strict && !indexed {
        let output = decode_pdf_compatible_compact(src, &options, &selection).map_err(error)?;
        let method = if let Some(c) = cached {
            Some(c.color_method)
        } else if boxed {
            Some(parse_container_lenient(src, &options)?.header.color.method)
        } else {
            None
        };
        (method, output)
    } else if !strict && indexed {
        if boxed {
            let file = parse_container_lenient(src, &options)?;
            if file.codestream_count() != 1 {
                return Err("PDF JPXDecode requires one codestream".into());
            }
            let stream = file.codestream(0).map_err(error)?.data();
            let output =
                decode_pdf_compatible_compact(stream, &options, &selection).map_err(error)?;
            (Some(file.header.color.method), output)
        } else {
            let output = decode_pdf_compatible_compact(src, &options, &selection).map_err(error)?;
            (None, output)
        }
    } else if boxed {
        if !indexed {
            if let Some(c) = cached {
                if c.codestream_count != 1 {
                    return Err("PDF JPXDecode requires one codestream".into());
                }
                let output = if c.brand == BoxType::JPH_BRAND {
                    decode_jph_selected(src, &options, &selection).map(DecodedImageOutput::Wide)
                } else if c.is_jp2_compatible {
                    decode_jp2_selected_compact(src, &options, &selection)
                } else if c.is_jpx_compatible {
                    decode_jpx_codestream_selected(src, 0, &options, &selection)
                        .map(DecodedImageOutput::Wide)
                } else {
                    decode_jp2_selected_compact(src, &options, &selection)
                }
                .map_err(error)?;
                (Some(c.color_method), output)
            } else {
                let file = jp2::parse(src, options.limits()).map_err(error)?;
                if file.codestream_count() != 1 {
                    return Err("PDF JPXDecode requires one codestream".into());
                }
                let output = if file.file_type.brand == BoxType::JPH_BRAND {
                    decode_jph_selected(src, &options, &selection).map(DecodedImageOutput::Wide)
                } else if file.file_type.is_compatible_with(BoxType::JP2_BRAND) {
                    decode_jp2_selected_compact(src, &options, &selection)
                } else if file.file_type.is_jpx_compatible() {
                    decode_jpx_codestream_selected(src, 0, &options, &selection)
                        .map(DecodedImageOutput::Wide)
                } else {
                    decode_jp2_selected_compact(src, &options, &selection)
                }
                .map_err(error)?;
                (Some(file.header.color.method), output)
            }
        } else {
            let file = jp2::parse(src, options.limits()).map_err(error)?;
            if file.codestream_count() != 1 {
                return Err("PDF JPXDecode requires one codestream".into());
            }
            let output = decode_codestream_selected_compact(
                file.codestream(0).map_err(error)?.data(),
                &options,
                &selection,
            )
            .map_err(error)?;
            (Some(file.header.color.method), output)
        }
    } else {
        let output =
            decode_codestream_selected_compact(src, &options, &selection).map_err(error)?;
        (None, output)
    };

    let mut colorspace = ColorSpace::Unknown;
    let mut is_sycc = false;
    if let Some(method) = color_method {
        match method {
            ColorMethod::Enumerated { color_space: 16 } => colorspace = ColorSpace::Rgb,
            ColorMethod::Enumerated { color_space: 17 } => colorspace = ColorSpace::Gray,
            ColorMethod::Enumerated { color_space: 12 } => colorspace = ColorSpace::Cmyk,
            ColorMethod::Enumerated { color_space: 18 } => {
                is_sycc = true;
            }
            _ => {}
        }
    }

    match output {
        DecodedImageOutput::Compact(image) => {
            let comps = image.components();
            let order = ordered_indices_from_defs(comps.len(), |i| comps[i].channel_definitions());
            if is_sycc {
                if comps.len() >= 3 {
                    return convert_compact_sycc_to_rgb(&image, &order);
                }
                colorspace = ColorSpace::Gray;
            } else if comps.len() == 3
                && comps[0].info().x_subsampling == comps[0].info().y_subsampling
                && comps[1].info().x_subsampling != 1
            {
                if is_sycc_subsampled_layout(comps[0].info(), comps[1].info(), comps[2].info()) {
                    return convert_compact_sycc_to_rgb(&image, &order);
                }
                colorspace = ColorSpace::Sycc;
            } else if comps.len() <= 2 {
                colorspace = ColorSpace::Gray;
            }
            let (width, height) = validate_compact(&image, &order)?;
            let info = ImageInfo { width, height, channels: comps.len() as u32, colorspace };
            Ok((info, DecodedBuffer::Compact { image, order }))
        }
        DecodedImageOutput::Wide(image) => {
            let comps = image.components();
            let order = ordered_indices_from_defs(comps.len(), |i| comps[i].channel_definitions());
            if is_sycc {
                if comps.len() >= 3 {
                    return convert_wide_sycc_to_rgb(
                        &image,
                        &ColorSpecification::enumerated(18),
                        &options,
                    );
                }
                colorspace = ColorSpace::Gray;
            } else if comps.len() == 3
                && comps[0].info().x_subsampling == comps[0].info().y_subsampling
                && comps[1].info().x_subsampling != 1
            {
                if is_sycc_subsampled_layout(comps[0].info(), comps[1].info(), comps[2].info()) {
                    return convert_wide_sycc_to_rgb(
                        &image,
                        &ColorSpecification::enumerated(18),
                        &options,
                    );
                }
                colorspace = ColorSpace::Sycc;
            } else if comps.len() <= 2 {
                colorspace = ColorSpace::Gray;
            }
            let (width, height) = validate_wide(&image, &order)?;
            let info = ImageInfo { width, height, channels: comps.len() as u32, colorspace };
            Ok((info, DecodedBuffer::Wide { image, order }))
        }
    }
}
