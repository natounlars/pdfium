// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

use jpeg2000_decoder::jp2::{self, BoxType, ColorMethod};
use jpeg2000_decoder::{
    codestream, convert_jp2_color, decode_codestream_selected, decode_jp2_selected,
    decode_jph_selected, decode_jpx_codestream_selected, decode_pdf_compatible, DecodeOptions,
    DecodeSelection, TypedComponent, TypedImage, TypedSamples,
};

#[cxx::bridge(namespace = "fxcodec::rust_jpx")]
mod ffi {
    enum ColorSpace {
        Unknown,
        Gray,
        Rgb,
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

enum DecodedPixels {
    Empty,
    Typed(TypedImage),
    Planar(Vec<u8>),
}

struct CachedContainer {
    color_method: ColorMethod,
    brand: BoxType,
    codestream_count: usize,
    src_len: usize,
}

struct Decoder {
    info: ImageInfo,
    pixels: DecodedPixels,
    error: String,
    cached_container: Option<CachedContainer>,
}

fn create() -> Box<Decoder> {
    Box::new(Decoder {
        info: ImageInfo { width: 0, height: 0, channels: 0, colorspace: ColorSpace::Unknown },
        pixels: DecodedPixels::Empty,
        error: String::new(),
        cached_container: None,
    })
}

fn is_boxed(src: &[u8]) -> bool {
    src.starts_with(b"\x00\x00\x00\x0cjP  \x0d\x0a\x87\x0a")
}

#[inline(always)]
fn sample_unsigned_to_byte(value: u64, precision: u8) -> u8 {
    if precision == 8 {
        value.min(255) as u8
    } else if precision < 8 {
        (value.min(255) << (8 - precision)).min(255) as u8
    } else {
        (value.saturating_add(1u64 << (precision - 9)) >> (precision - 8)).min(255) as u8
    }
}

#[inline(always)]
fn sample_signed_to_byte(value: i64, precision: u8) -> u8 {
    if precision == 8 {
        value.saturating_add(128).clamp(0, 255) as u8
    } else {
        let value = i128::from(value) + (1i128 << (precision - 1));
        let rounded = if precision <= 8 {
            value << (8 - precision)
        } else {
            (value + (1i128 << (precision - 9))) >> (precision - 8)
        };
        rounded.clamp(0, 255) as u8
    }
}

fn allocate_pixels(width: u32, height: u32, count: usize) -> Result<(usize, Vec<u8>), String> {
    let area = (width as usize).checked_mul(height as usize).ok_or("JPX image size overflow")?;
    let size = area.checked_mul(count).ok_or("JPX output size overflow")?;
    let mut pixels = Vec::new();
    pixels.try_reserve_exact(size).map_err(|e| e.to_string())?;
    Ok((area, pixels))
}

fn validate_typed_geometry(image: &TypedImage) -> Result<(), String> {
    let area = (image.width() as usize)
        .checked_mul(image.height() as usize)
        .ok_or("JPX image size overflow")?;
    let _ = area.checked_mul(image.components().len()).ok_or("JPX output size overflow")?;
    for channel in image.components() {
        let info = channel.info();
        if channel.width() != image.width()
            || channel.height() != image.height()
            || !(1..=64).contains(&info.precision)
        {
            return Err("unsupported JPX component geometry or precision".into());
        }
        let sample_len = match channel.samples() {
            TypedSamples::Signed(values) => values.len(),
            TypedSamples::Unsigned(values) => values.len(),
        };
        if sample_len != area {
            return Err("unexpected JPX component sample count".into());
        }
    }
    Ok(())
}

fn u8_plane(component: &TypedComponent, area: usize) -> Option<&[u64]> {
    let info = component.info();
    if info.signed || info.precision != 8 {
        return None;
    }
    match component.samples() {
        TypedSamples::Unsigned(values) if values.len() == area => Some(values),
        _ => None,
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
            jpeg2000_decoder::inspect_pdf_compatible(src, &options)
        } else if is_boxed(src) {
            jp2::parse(src, options.limits()).and_then(|file| {
                let cached = CachedContainer {
                    color_method: file.header.color.method,
                    brand: file.file_type.brand,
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
                self.info.width = size.width;
                self.info.height = size.height;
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
            Ok((info, pixels)) => {
                self.info = info;
                self.pixels = pixels;
                true
            }
            Err(error) => {
                self.error = error;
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
        match &self.pixels {
            DecodedPixels::Empty => false,
            DecodedPixels::Typed(image) => {
                let comps = image.components();
                if comps.len() != channels {
                    return false;
                }
                if count == 1 {
                    if let Some(s0) = u8_plane(&comps[0], area) {
                        for (row, in_row) in
                            dest.chunks_exact_mut(pitch).zip(s0.chunks_exact(width))
                        {
                            for (dst, &v) in row[..width].iter_mut().zip(in_row) {
                                *dst = v.min(255) as u8;
                            }
                            if row_bytes < pitch {
                                row[row_bytes..].fill(0xff);
                            }
                        }
                        return true;
                    }
                } else if count == 3 {
                    if let (Some(p0), Some(p1), Some(p2)) = (
                        u8_plane(&comps[0], area),
                        u8_plane(&comps[1], area),
                        u8_plane(&comps[2], area),
                    ) {
                        let (s0, s1, s2) = if swap_rgb { (p2, p1, p0) } else { (p0, p1, p2) };
                        for (row, ((r0, r1), r2)) in dest.chunks_exact_mut(pitch).zip(
                            s0.chunks_exact(width)
                                .zip(s1.chunks_exact(width))
                                .zip(s2.chunks_exact(width)),
                        ) {
                            for (px, ((&v0, &v1), &v2)) in row[..row_bytes]
                                .chunks_exact_mut(3)
                                .zip(r0.iter().zip(r1.iter()).zip(r2.iter()))
                            {
                                px[0] = v0.min(255) as u8;
                                px[1] = v1.min(255) as u8;
                                px[2] = v2.min(255) as u8;
                            }
                            if row_bytes < pitch {
                                row[row_bytes..].fill(0xff);
                            }
                        }
                        return true;
                    }
                } else if count == 4 {
                    if let (Some(p0), Some(p1), Some(p2), Some(p3)) = (
                        u8_plane(&comps[0], area),
                        u8_plane(&comps[1], area),
                        u8_plane(&comps[2], area),
                        u8_plane(&comps[3], area),
                    ) {
                        let (s0, s1, s2, s3) =
                            if swap_rgb { (p2, p1, p0, p3) } else { (p0, p1, p2, p3) };
                        for (row, (((r0, r1), r2), r3)) in dest.chunks_exact_mut(pitch).zip(
                            s0.chunks_exact(width)
                                .zip(s1.chunks_exact(width))
                                .zip(s2.chunks_exact(width))
                                .zip(s3.chunks_exact(width)),
                        ) {
                            for (px, (((&v0, &v1), &v2), &v3)) in row[..row_bytes]
                                .chunks_exact_mut(4)
                                .zip(r0.iter().zip(r1.iter()).zip(r2.iter()).zip(r3.iter()))
                            {
                                px[0] = v0.min(255) as u8;
                                px[1] = v1.min(255) as u8;
                                px[2] = v2.min(255) as u8;
                                px[3] = v3.min(255) as u8;
                            }
                            if row_bytes < pitch {
                                row[row_bytes..].fill(0xff);
                            }
                        }
                        return true;
                    }
                }
                for comp in &comps[..count] {
                    let len = match comp.samples() {
                        TypedSamples::Signed(values) => values.len(),
                        TypedSamples::Unsigned(values) => values.len(),
                    };
                    if len != area {
                        return false;
                    }
                }
                for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
                    let base = y * width;
                    for (x, pixel) in row[..row_bytes].chunks_exact_mut(count).enumerate() {
                        for (i, dst) in pixel.iter_mut().enumerate() {
                            let channel = if swap_rgb && (i == 0 || i == 2) { 2 - i } else { i };
                            let comp = &comps[channel];
                            let precision = comp.info().precision;
                            *dst = match comp.samples() {
                                TypedSamples::Signed(values) => {
                                    sample_signed_to_byte(values[base + x], precision)
                                }
                                TypedSamples::Unsigned(values) => {
                                    sample_unsigned_to_byte(values[base + x], precision)
                                }
                            };
                        }
                    }
                    if row_bytes < pitch {
                        row[row_bytes..].fill(0xff);
                    }
                }
                true
            }
            DecodedPixels::Planar(pixels) => {
                if area.checked_mul(channels) != Some(pixels.len()) {
                    return false;
                }
                if count == 3 {
                    let p0 = &pixels[..area];
                    let p1 = &pixels[area..2 * area];
                    let p2 = &pixels[2 * area..3 * area];
                    let (s0, s1, s2) = if swap_rgb { (p2, p1, p0) } else { (p0, p1, p2) };
                    for (row, ((r0, r1), r2)) in dest.chunks_exact_mut(pitch).zip(
                        s0.chunks_exact(width)
                            .zip(s1.chunks_exact(width))
                            .zip(s2.chunks_exact(width)),
                    ) {
                        for (px, ((&v0, &v1), &v2)) in row[..row_bytes]
                            .chunks_exact_mut(3)
                            .zip(r0.iter().zip(r1.iter()).zip(r2.iter()))
                        {
                            px[0] = v0;
                            px[1] = v1;
                            px[2] = v2;
                        }
                        if row_bytes < pitch {
                            row[row_bytes..].fill(0xff);
                        }
                    }
                    return true;
                }
                for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
                    for (x, pixel) in row[..row_bytes].chunks_exact_mut(count).enumerate() {
                        for (i, dst) in pixel.iter_mut().enumerate() {
                            let channel = if swap_rgb && (i == 0 || i == 2) { 2 - i } else { i };
                            *dst = pixels[channel * area + y * width + x];
                        }
                    }
                    if row_bytes < pitch {
                        row[row_bytes..].fill(0xff);
                    }
                }
                true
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
) -> Result<(ImageInfo, DecodedPixels), String> {
    let options = DecodeOptions::default();
    let selection = DecodeSelection::default().with_discard_levels(discard);
    let error = |e| format!("{e:?}");
    let boxed = is_boxed(src);
    let cached =
        if strict && !indexed && boxed { cached.filter(|c| c.src_len == src.len()) } else { None };
    let recovered = if !strict && !indexed {
        Some(decode_pdf_compatible(src, &options, &selection).map_err(error)?)
    } else {
        None
    };
    let discarded_eol =
        recovered.as_ref().map_or(0, |result| result.recovery.discarded_pdf_eol_bytes);
    let metadata_end =
        src.len().checked_sub(discarded_eol.into()).ok_or("invalid recovery length")?;
    let need_container = boxed
        && (cached.is_none()
            || matches!(
                cached.map(|c| c.color_method),
                Some(ColorMethod::Enumerated { color_space: 18 })
            ));
    let container = if need_container {
        Some(jp2::parse(&src[..metadata_end], options.limits()).map_err(error)?)
    } else {
        None
    };

    let color_method = if indexed {
        None
    } else if let Some(file) = &container {
        Some(file.header.color.method)
    } else {
        cached.map(|c| c.color_method)
    };

    let image = if let Some(result) = recovered {
        Ok(result.image)
    } else if boxed {
        let (codestream_count, brand) = if let Some(file) = &container {
            (file.codestream_count(), file.file_type.brand)
        } else if let Some(c) = cached {
            (c.codestream_count, c.brand)
        } else {
            return Err("missing JP2 container".into());
        };
        if codestream_count != 1 {
            return Err("PDF JPXDecode requires one codestream".into());
        }
        if indexed {
            let file = container.as_ref().ok_or("missing JP2 container")?;
            decode_codestream_selected(
                file.codestream(0).map_err(error)?.data(),
                &options,
                &selection,
            )
        } else if brand == BoxType::JPH_BRAND {
            decode_jph_selected(src, &options, &selection)
        } else if brand == BoxType::JPX_BRAND {
            decode_jpx_codestream_selected(src, 0, &options, &selection)
        } else {
            decode_jp2_selected(src, &options, &selection)
        }
    } else {
        decode_codestream_selected(src, &options, &selection)
    }
    .map_err(error)?;

    let mut colorspace = ColorSpace::Unknown;
    if let Some(method) = color_method {
        match method {
            ColorMethod::Enumerated { color_space: 16 } => colorspace = ColorSpace::Rgb,
            ColorMethod::Enumerated { color_space: 17 } => colorspace = ColorSpace::Gray,
            ColorMethod::Enumerated { color_space: 12 } => colorspace = ColorSpace::Cmyk,
            ColorMethod::Enumerated { color_space: 18 } => {
                let file = container.as_ref().ok_or("missing JP2 container for sYCC")?;
                let rgb = convert_jp2_color(&image, &file.header.color, options.limits())
                    .map_err(error)?;
                let (area, mut pixels) =
                    allocate_pixels(rgb.width(), rgb.height(), rgb.channels().len())?;
                for channel in rgb.channels() {
                    if channel.samples().len() != area {
                        return Err("unexpected JPX converted sample count".into());
                    }
                    pixels.extend(
                        channel
                            .samples()
                            .iter()
                            .map(|&v| sample_unsigned_to_byte(v.into(), rgb.precision())),
                    );
                }
                return Ok((
                    ImageInfo {
                        width: rgb.width(),
                        height: rgb.height(),
                        channels: rgb.channels().len() as u32,
                        colorspace: ColorSpace::Rgb,
                    },
                    DecodedPixels::Planar(pixels),
                ));
            }
            _ => {}
        }
    }
    validate_typed_geometry(&image)?;
    if image.components().len() <= 2 {
        colorspace = ColorSpace::Gray;
    }
    let info = ImageInfo {
        width: image.width(),
        height: image.height(),
        channels: image.components().len() as u32,
        colorspace,
    };
    Ok((info, DecodedPixels::Typed(image)))
}
