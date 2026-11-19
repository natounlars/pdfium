// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

use jpeg2000_decoder::jp2::{self, BoxType, ColorMethod};
use jpeg2000_decoder::{
    codestream, convert_jp2_color, decode_codestream_selected, decode_jp2_selected,
    decode_jph_selected, decode_jpx_codestream_selected, decode_pdf_compatible, DecodeOptions,
    DecodeSelection, TypedImage, TypedSamples,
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

struct Decoder {
    info: ImageInfo,
    pixels: Vec<u8>,
    error: String,
}

fn create() -> Box<Decoder> {
    Box::new(Decoder {
        info: ImageInfo { width: 0, height: 0, channels: 0, colorspace: ColorSpace::Unknown },
        pixels: Vec::new(),
        error: String::new(),
    })
}

fn is_boxed(src: &[u8]) -> bool {
    src.starts_with(b"\x00\x00\x00\x0cjP  \x0d\x0a\x87\x0a")
}

fn sample_to_byte(value: i128, precision: u8, signed: bool) -> u8 {
    let value = if signed { value + (1i128 << (precision - 1)) } else { value };
    let rounded = if precision <= 8 {
        value << (8 - precision)
    } else {
        (value + (1i128 << (precision - 9))) >> (precision - 8)
    };
    rounded.clamp(0, 255) as u8
}

fn allocate_pixels(width: u32, height: u32, count: usize) -> Result<(usize, Vec<u8>), String> {
    let area = (width as usize).checked_mul(height as usize).ok_or("JPX image size overflow")?;
    let size = area.checked_mul(count).ok_or("JPX output size overflow")?;
    let mut pixels = Vec::new();
    pixels.try_reserve_exact(size).map_err(|e| e.to_string())?;
    Ok((area, pixels))
}

fn pack(image: &TypedImage) -> Result<Vec<u8>, String> {
    let (area, mut pixels) =
        allocate_pixels(image.width(), image.height(), image.components().len())?;
    for channel in image.components() {
        let info = channel.info();
        if channel.width() != image.width()
            || channel.height() != image.height()
            || !(1..=64).contains(&info.precision)
        {
            return Err("unsupported JPX component geometry or precision".into());
        }
        match channel.samples() {
            TypedSamples::Signed(values) if values.len() == area => pixels
                .extend(values.iter().map(|&v| sample_to_byte(v.into(), info.precision, true))),
            TypedSamples::Unsigned(values) if values.len() == area => pixels
                .extend(values.iter().map(|&v| sample_to_byte(v.into(), info.precision, false))),
            _ => return Err("unexpected JPX component sample count".into()),
        }
    }
    Ok(pixels)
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
        let result = if !strict {
            jpeg2000_decoder::inspect_pdf_compatible(src, &options)
        } else if is_boxed(src) {
            jp2::parse(src, options.limits())
                .and_then(|file| codestream::parse(file.codestream(0)?.data(), options.limits()))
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
        match decode_image(src, discard, indexed, strict) {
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
            || area.checked_mul(channels) != Some(self.pixels.len())
        {
            return false;
        }
        let dest = &mut dest[..output_size];
        dest.fill(0xff);
        for (y, row) in dest.chunks_exact_mut(pitch).enumerate() {
            for (x, pixel) in row[..row_bytes].chunks_exact_mut(count).enumerate() {
                for (i, dst) in pixel.iter_mut().enumerate() {
                    let channel = if swap_rgb && (i == 0 || i == 2) { 2 - i } else { i };
                    *dst = self.pixels[channel * area + y * width + x];
                }
            }
        }
        true
    }
}

fn decode_image(
    src: &[u8],
    discard: u8,
    indexed: bool,
    strict: bool,
) -> Result<(ImageInfo, Vec<u8>), String> {
    let options = DecodeOptions::default();
    let selection = DecodeSelection::default().with_discard_levels(discard);
    let error = |e| format!("{e:?}");
    let recovered = if !strict && !indexed {
        Some(decode_pdf_compatible(src, &options, &selection).map_err(error)?)
    } else {
        None
    };
    let discarded_eol =
        recovered.as_ref().map_or(0, |result| result.recovery.discarded_pdf_eol_bytes);
    let metadata_end =
        src.len().checked_sub(discarded_eol.into()).ok_or("invalid recovery length")?;
    let container = if is_boxed(src) {
        Some(jp2::parse(&src[..metadata_end], options.limits()).map_err(error)?)
    } else {
        None
    };
    let mut colorspace = ColorSpace::Unknown;
    let image = if let Some(result) = recovered {
        Ok(result.image)
    } else if let Some(file) = &container {
        if file.codestream_count() != 1 {
            return Err("PDF JPXDecode requires one codestream".into());
        }
        if indexed {
            decode_codestream_selected(
                file.codestream(0).map_err(error)?.data(),
                &options,
                &selection,
            )
        } else if file.file_type.brand == BoxType::JPH_BRAND {
            decode_jph_selected(src, &options, &selection)
        } else if file.file_type.brand == BoxType::JPX_BRAND {
            decode_jpx_codestream_selected(src, 0, &options, &selection)
        } else {
            decode_jp2_selected(src, &options, &selection)
        }
    } else {
        decode_codestream_selected(src, &options, &selection)
    }
    .map_err(error)?;

    if let Some(file) = container.as_ref().filter(|_| !indexed) {
        match file.header.color.method {
            ColorMethod::Enumerated { color_space: 16 } => colorspace = ColorSpace::Rgb,
            ColorMethod::Enumerated { color_space: 17 } => colorspace = ColorSpace::Gray,
            ColorMethod::Enumerated { color_space: 12 } => colorspace = ColorSpace::Cmyk,
            ColorMethod::Enumerated { color_space: 18 } => {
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
                            .map(|&v| sample_to_byte(v.into(), rgb.precision(), false)),
                    );
                }
                return Ok((
                    ImageInfo {
                        width: rgb.width(),
                        height: rgb.height(),
                        channels: rgb.channels().len() as u32,
                        colorspace: ColorSpace::Rgb,
                    },
                    pixels,
                ));
            }
            _ => {}
        }
    }
    if image.components().len() <= 2 {
        colorspace = ColorSpace::Gray;
    }
    let info = ImageInfo {
        width: image.width(),
        height: image.height(),
        channels: image.components().len() as u32,
        colorspace,
    };
    Ok((info, pack(&image)?))
}
