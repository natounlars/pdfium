// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use crate::fxcrt::{
    checked_cast_u32, CeilDiv_i32, Fx2DSizeOrDie, FxAlignToBoundary32, FX_RECT, FX_SAFE_INT32,
};
use crate::jbig2_define::kJBig2MaxImageSize;

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum JBig2ComposeOp {
    JBIG2_COMPOSE_OR = 0,
    JBIG2_COMPOSE_AND = 1,
    JBIG2_COMPOSE_XOR = 2,
    JBIG2_COMPOSE_XNOR = 3,
    JBIG2_COMPOSE_REPLACE = 4,
}

impl JBig2ComposeOp {
    // static_cast<JBig2ComposeOp>(value) for a value in [0, 3].
    pub fn from_u8(value: u8) -> Self {
        match value {
            0 => JBig2ComposeOp::JBIG2_COMPOSE_OR,
            1 => JBig2ComposeOp::JBIG2_COMPOSE_AND,
            2 => JBig2ComposeOp::JBIG2_COMPOSE_XOR,
            3 => JBig2ComposeOp::JBIG2_COMPOSE_XNOR,
            _ => unreachable!(),
        }
    }
}

const kMaxImagePixels: i32 = i32::MAX - 31;
const kMaxImageBytes: i32 = kMaxImagePixels / 8;

fn BitIndexToByte(index: u32) -> u32 {
    index / 8
}

fn BitIndexToAlignedUint32(index: u32) -> u32 {
    index / 32
}

fn GetMiddleElementCount(xd0: i32, xd1: i32) -> usize {
    usize::try_from((xd1 / 32) - CeilDiv_i32(xd0, 32)).unwrap()
}

#[inline]
fn DoCompose(op: JBig2ComposeOp, val1: u32, val2: u32) -> u32 {
    match op {
        JBig2ComposeOp::JBIG2_COMPOSE_OR => val1 | val2,
        JBig2ComposeOp::JBIG2_COMPOSE_AND => val1 & val2,
        JBig2ComposeOp::JBIG2_COMPOSE_XOR => val1 ^ val2,
        JBig2ComposeOp::JBIG2_COMPOSE_XNOR => !(val1 ^ val2),
        JBig2ComposeOp::JBIG2_COMPOSE_REPLACE => val1,
    }
}

#[inline]
fn DoComposeWithMask(op: JBig2ComposeOp, val1: u32, val2: u32, mask: u32) -> u32 {
    (val2 & !mask) | (DoCompose(op, val1, val2) & mask)
}

// The C++ code looks at image rows as spans of uint32_t and converts each
// element it reads or writes with FromBE32(). Reinterpreting bytes as words
// needs unsafe code in Rust, so here, a span of N uint32_t elements is a slice
// of 4 * N bytes instead, and these read and write the element at the start
// of such a slice. They include the FromBE32().
#[inline]
fn FromBE32(elem: &[u8]) -> u32 {
    u32::from_be_bytes([elem[0], elem[1], elem[2], elem[3]])
}

#[inline]
fn ToBE32(elem: &mut [u8], value: u32) {
    elem[..4].copy_from_slice(&value.to_be_bytes());
}

// span.take_first_elem()
#[inline]
fn take_first_elem(span: &mut &[u8]) -> u32 {
    let value = FromBE32(span);
    *span = &span[4..];
    value
}

// span.take_first<1u>()
#[inline]
fn take_first<'s>(span: &mut &'s mut [u8]) -> &'s mut [u8] {
    let (first, rest) = std::mem::take(span).split_at_mut(4);
    *span = rest;
    first
}

// fxcrt::Zip() of two such spans. Like it, requires `first` to not be longer
// than `second`.
#[inline]
fn Zip<'s>(
    first: &'s mut [u8],
    second: &'s [u8],
) -> impl Iterator<Item = (&'s mut [u8], &'s [u8])> {
    assert!(first.len() <= second.len());
    first.chunks_exact_mut(4).zip(second.chunks_exact(4))
}

// core/fxcrt/maybe_owned_data_vector.h
enum MaybeOwnedDataVector<'a> {
    Owned(Vec<u8>),
    Unowned(&'a mut [u8]),
}

impl MaybeOwnedDataVector<'_> {
    #[inline]
    fn span(&self) -> &[u8] {
        match self {
            MaybeOwnedDataVector::Owned(data) => data,
            MaybeOwnedDataVector::Unowned(span) => span,
        }
    }

    #[inline]
    fn span_mut(&mut self) -> &mut [u8] {
        match self {
            MaybeOwnedDataVector::Owned(data) => data,
            MaybeOwnedDataVector::Unowned(span) => span,
        }
    }
}

// A row of an image, as CJBig2_Image::GetLine() returns it in the C++ code.
//
// The C++ decoders hold on to spans of several rows of an image while they
// write to one of them, and some of those spans can even be the row that is
// being written. Rust does not allow that for slices, so code that does this
// uses this instead: where an image's row starts in the image's data, if the
// row exists.
#[derive(Clone, Copy, Default)]
pub struct JBig2Line(Option<usize>);

impl JBig2Line {
    #[allow(dead_code)]
    pub fn empty(&self) -> bool {
        self.0.is_none()
    }
}

// An image that does not own its data refers to data that lives for `'a`.
// Only the page image that CJBig2_Context decodes into does that. Everything
// else uses CJBig2_Image below, like the C++ code.
pub struct CJBig2_ImageBase<'a> {
    data_: MaybeOwnedDataVector<'a>,
    width_: i32,  // 1-bit pixels
    height_: i32, // lines
    stride_: i32, // bytes, must be multiple of 4.
}

pub type CJBig2_Image = CJBig2_ImageBase<'static>;

impl<'a> CJBig2_ImageBase<'a> {
    pub fn new(w: i32, h: i32) -> Self {
        let mut this = Self {
            data_: MaybeOwnedDataVector::Owned(Vec::new()),
            width_: 0,
            height_: 0,
            stride_: 0,
        };
        if w <= 0 || h <= 0 || w > kMaxImagePixels {
            return this;
        }

        let stride_pixels = FxAlignToBoundary32(w);
        if h > kMaxImagePixels / stride_pixels {
            return this;
        }

        this.width_ = w;
        this.height_ = h;
        this.stride_ = stride_pixels / 8;
        assert!(this.stride_ >= 0);
        this.data_ =
            MaybeOwnedDataVector::Owned(vec![0u8; Fx2DSizeOrDie(this.stride_, this.height_)]);
        this
    }

    // The C++ code overloads the constructor. This is
    // CJBig2_Image(int32_t w, int32_t h, int32_t stride, span<uint8_t> pBuf).
    pub fn new_with_buffer(w: i32, h: i32, stride: i32, pBuf: &'a mut [u8]) -> Self {
        let mut this = Self {
            data_: MaybeOwnedDataVector::Owned(Vec::new()),
            width_: 0,
            height_: 0,
            stride_: 0,
        };
        if w < 0 || h < 0 {
            return this;
        }

        // Stride must be word-aligned.
        if stride < 0 || stride > kMaxImageBytes || stride % 4 != 0 {
            return this;
        }

        let stride_pixels = 8 * stride;
        // The C++ code divides by `stride_pixels` here even if it is 0. Reject
        // that instead: an image without columns has no data to decode into.
        if stride_pixels == 0 || stride_pixels < w || h > kMaxImagePixels / stride_pixels {
            return this;
        }

        if stride > 0 && h > 0 && pBuf.is_empty() {
            return this;
        }

        this.width_ = w;
        this.height_ = h;
        this.stride_ = stride;
        assert!(this.stride_ >= 0);
        this.data_ =
            MaybeOwnedDataVector::Unowned(&mut pBuf[..Fx2DSizeOrDie(this.stride_, this.height_)]);
        this
    }

    pub fn IsValidImageSize(w: i32, h: i32) -> bool {
        w > 0 && w <= kJBig2MaxImageSize && h > 0 && h <= kJBig2MaxImageSize
    }

    pub fn width(&self) -> i32 {
        self.width_
    }
    pub fn height(&self) -> i32 {
        self.height_
    }
    pub fn stride(&self) -> i32 {
        self.stride_
    }

    pub fn has_data(&self) -> bool {
        !self.data_.span().is_empty()
    }

    #[inline]
    pub fn span(&self) -> &[u8] {
        self.data_.span()
    }

    #[inline]
    pub fn span_mut(&mut self) -> &mut [u8] {
        self.data_.span_mut()
    }

    // Gets / Sets pixels at position `x` in `line`. Assumes `line` came from
    // GetLine() from the same instance.
    // - GetPixel() returns 0 if `x` is out of bounds.
    // - SetPixel() is a no-op if `x` is out of bounds`.
    #[inline]
    pub fn GetPixel(&self, x: i32, line: JBig2Line) -> i32 {
        let Some(line) = line.0 else {
            return 0;
        };
        if x < 0 || x >= self.width_ {
            return 0;
        }

        let m = BitIndexToByte(x as u32);
        let n = x & 7;
        ((self.span()[line + m as usize] >> (7 - n)) & 1) as i32
    }

    #[inline]
    pub fn SetPixel(&mut self, x: i32, line: JBig2Line, v: i32) {
        let Some(line) = line.0 else {
            return;
        };
        if x < 0 || x >= self.width_ {
            return;
        }

        let m = BitIndexToByte(x as u32);
        let n: u8 = 1 << (7 - (x & 7));
        if v != 0 {
            self.span_mut()[line + m as usize] |= n;
        } else {
            self.span_mut()[line + m as usize] &= !n;
        }
    }

    // Returns an empty line if `y` is out of bounds, or if there is no data.
    pub fn GetLine(&self, y: i32) -> JBig2Line {
        JBig2Line(self.GetLineOffset(y))
    }

    // Like GetLine(), for code that reads or writes whole bytes of a row.
    // Returns an empty slice if `y` is out of bounds, or if there is no data.
    pub fn GetLineSpan(&self, y: i32) -> &[u8] {
        let Some(offset) = self.GetLineOffset(y) else {
            return &[];
        };
        &self.span()[offset..][..self.stride_ as usize]
    }

    pub fn GetLineSpanMut(&mut self, y: i32) -> &mut [u8] {
        let Some(offset) = self.GetLineOffset(y) else {
            return &mut [];
        };
        let stride = self.stride_ as usize;
        &mut self.span_mut()[offset..][..stride]
    }

    // Returns the writable row `y` and the row above it. Either is empty if it
    // is out of bounds, or if there is no data.
    pub fn GetLineSpanMutAndPrev(&mut self, y: i32) -> (&mut [u8], &[u8]) {
        let Some(offset) = self.GetLineOffset(y) else {
            return (&mut [], &[]);
        };
        let stride = self.stride_ as usize;
        let (before, line) = self.span_mut().split_at_mut(offset);
        let prev: &[u8] = if y > 0 { &before[offset - stride..] } else { &[] };
        (&mut line[..stride], prev)
    }

    pub fn CopyLine(&mut self, dest: JBig2Line, src: JBig2Line) {
        let Some(dest) = dest.0 else {
            return;
        };

        let stride = self.stride_ as usize;
        let Some(src) = src.0 else {
            self.span_mut()[dest..][..stride].fill(0);
            return;
        };
        self.span_mut().copy_within(src..src + stride, dest);
    }

    pub fn Fill(&mut self, v: bool) {
        self.span_mut().fill(if v { 0xff } else { 0 });
    }

    pub fn ComposeFrom(
        &mut self,
        x: i64,
        y: i64,
        pSrc: &CJBig2_ImageBase,
        op: JBig2ComposeOp,
    ) -> bool {
        self.has_data() && pSrc.ComposeTo(self, x, y, op)
    }

    pub fn ComposeFromWithRect(
        &mut self,
        x: i64,
        y: i64,
        pSrc: &CJBig2_ImageBase,
        rtSrc: &FX_RECT,
        op: JBig2ComposeOp,
    ) -> bool {
        self.has_data() && pSrc.ComposeToWithRect(self, x, y, rtSrc, op)
    }

    pub fn SubImage(&self, x: i32, y: i32, w: i32, h: i32) -> Box<CJBig2_Image> {
        let mut image = Box::new(CJBig2_Image::new(w, h));
        if !image.has_data() || !self.has_data() {
            return image;
        }

        if x < 0 || x >= self.width_ || y < 0 || y >= self.height_ {
            return image;
        }

        // Fast case when byte-aligned, normal slow case otherwise.
        if (x & 7) == 0 {
            self.SubImageFast(x as u32, y as u32, w, h, &mut image);
        } else {
            self.SubImageSlow(x as u32, y as u32, w, h, &mut image);
        }

        image
    }

    pub fn Expand(&mut self, h: i32, v: bool) {
        if !self.has_data() || h <= self.height_ || h > kMaxImageBytes / self.stride_ {
            return;
        }

        // Save for use later. See note below.
        let current_size = self.span().len();

        // Won't die unless `kMaxImageBytes` were to be increased someday.
        let desired_size = Fx2DSizeOrDie(h, self.stride_);

        // NOTE: Updating `data_` instantly changes subsequent span() calls.
        match &mut self.data_ {
            MaybeOwnedDataVector::Owned(data) => data.resize(desired_size, 0),
            MaybeOwnedDataVector::Unowned(external_buffer) => {
                let mut data = vec![0u8; desired_size];
                data[..external_buffer.len()].copy_from_slice(external_buffer);
                self.data_ = MaybeOwnedDataVector::Owned(data);
            }
        }
        self.span_mut()[current_size..].fill(if v { 0xff } else { 0 });
        self.height_ = h;
    }

    pub fn ComposeTo(
        &self,
        pDst: &mut CJBig2_ImageBase,
        x: i64,
        y: i64,
        op: JBig2ComposeOp,
    ) -> bool {
        self.has_data()
            && self.ComposeToInternal(
                pDst,
                x,
                y,
                op,
                &FX_RECT::new(0, 0, self.width_, self.height_),
            )
    }

    fn GetLineOffset(&self, y: i32) -> Option<usize> {
        if !self.has_data() || y < 0 || y >= self.height_ {
            return None;
        }

        // Since `y` is in [0, height), this is safe without `FX_SAFE_SIZE_T`.
        Some(self.stride_ as usize * y as usize)
    }

    // Returns an empty span if `y`, `count`, or `y + count` is out of bounds,
    // or if there is no data.
    fn GetLines32(&self, y: i32, count: i32) -> &[u8] {
        let Some(offset) = self.GetLineOffset(y) else {
            return &[];
        };
        // `GetLineOffset()` verified `y` is in bounds.
        if count <= 0 || count > self.height_ - y {
            return &[];
        }
        &self.span()[offset..][..self.stride_ as usize * count as usize]
    }

    fn GetLines32Mut(&mut self, y: i32, count: i32) -> &mut [u8] {
        let Some(offset) = self.GetLineOffset(y) else {
            return &mut [];
        };
        // `GetLineOffset()` verified `y` is in bounds.
        if count <= 0 || count > self.height_ - y {
            return &mut [];
        }
        let size = self.stride_ as usize * count as usize;
        &mut self.span_mut()[offset..][..size]
    }

    // Returns stride in terms of number of uint32_t.
    // No rounding issues since `stride_` is a multiple of 4.
    fn stride32(&self) -> u32 {
        self.stride_ as u32 / 4
    }

    fn ComposeToWithRect(
        &self,
        pDst: &mut CJBig2_ImageBase,
        x: i64,
        y: i64,
        rtSrc: &FX_RECT,
        op: JBig2ComposeOp,
    ) -> bool {
        self.has_data() && self.ComposeToInternal(pDst, x, y, op, rtSrc)
    }

    // SubImage() already checked `x` and `y` are valid.
    fn SubImageFast(&self, x: u32, y: u32, _w: i32, _h: i32, image: &mut CJBig2_Image) {
        let m = BitIndexToByte(x) as usize;
        // SubImage() made sure `x` is [0, width_).
        assert!(self.stride_ as usize > m);
        let bytes_to_copy = std::cmp::min(image.stride_ as usize, self.stride_ as usize - m);
        // SubImage() made sure both images have data.
        assert!(bytes_to_copy > 0);
        let lines_to_copy = std::cmp::min(image.height_, (self.height_ as u32 - y) as i32);
        for i in 0..lines_to_copy {
            let src = &self.GetLineSpan(y as i32 + i)[m..][..bytes_to_copy];
            image.GetLineSpanMut(i)[..bytes_to_copy].copy_from_slice(src);
        }
    }

    fn SubImageSlow(&self, x: u32, y: u32, _w: i32, _h: i32, image: &mut CJBig2_Image) {
        let m = BitIndexToAlignedUint32(x);
        // SubImage() made sure `x` is [0, width_).
        assert!(self.stride32() > m);
        let n = x & 31;
        let src_elems_count = self.stride32() - m;
        let elems_to_copy = std::cmp::min(image.stride32(), src_elems_count);
        // SubImage() made sure both images have data. The strides are always a
        // multiple of 4.
        assert!(elems_to_copy > 0);
        let lines_to_copy = std::cmp::min(image.height_, (self.height_ as u32 - y) as i32);
        let stride = self.stride_ as usize;
        let image_stride = image.stride_ as usize;
        let mut src_lines = self.GetLines32(y as i32, lines_to_copy);
        let mut dest_lines = image.GetLines32Mut(0, lines_to_copy);
        assert!(!dest_lines.is_empty());
        while !dest_lines.is_empty() {
            let mut src = &src_lines[4 * m as usize..][..4 * src_elems_count as usize];
            let dest = &mut dest_lines[..4 * elems_to_copy as usize];
            let mut saved_src_elem = take_first_elem(&mut src);
            let (dest_zip, dest_remaining) =
                dest.split_at_mut(std::cmp::min(dest.len(), src.len()));
            for (dest_elem, src_elem) in Zip(dest_zip, src) {
                let next_src_elem = FromBE32(src_elem);
                ToBE32(dest_elem, (saved_src_elem << n) | (next_src_elem >> (32 - n)));
                saved_src_elem = next_src_elem;
            }
            if !dest_remaining.is_empty() {
                ToBE32(dest_remaining, saved_src_elem << n);
            }
            src_lines = &src_lines[stride..];
            dest_lines = &mut std::mem::take(&mut dest_lines)[image_stride..];
        }
    }

    fn ComposeToInternal(
        &self,
        pDst: &mut CJBig2_ImageBase,
        x_in: i64,
        y_in: i64,
        op: JBig2ComposeOp,
        rtSrc: &FX_RECT,
    ) -> bool {
        debug_assert!(self.has_data());

        // TODO(weili): Check whether the range check is correct. Should
        // x>=1048576?
        if x_in < -1048576 || x_in > 1048576 || y_in < -1048576 || y_in > 1048576 {
            return false;
        }
        let x = x_in as i32;
        let y = y_in as i32;

        let sw = rtSrc.Width();
        let sh = rtSrc.Height();

        let xs0 = if x < 0 { -x } else { 0 };
        let xs1;
        let mut iChecked = FX_SAFE_INT32::new(pDst.width_);
        iChecked -= x;
        if iChecked.IsValid() && sw > iChecked.ValueOrDie() {
            xs1 = iChecked.ValueOrDie();
        } else {
            xs1 = sw;
        }

        let ys0 = if y < 0 { -y } else { 0 };
        let ys1;
        iChecked = FX_SAFE_INT32::new(pDst.height_);
        iChecked -= y;
        if iChecked.IsValid() && sh > iChecked.ValueOrDie() {
            ys1 = iChecked.ValueOrDie();
        } else {
            ys1 = sh;
        }

        if ys0 >= ys1 || xs0 >= xs1 {
            return false;
        }

        let xd0 = std::cmp::max(x, 0);
        let yd0 = std::cmp::max(y, 0);
        let w = xs1 - xs0;
        let h = ys1 - ys0;
        let xd1 = xd0 + w;
        let d1 = (xd0 & 31) as u32;
        let d2 = (xd1 & 31) as u32;
        let s1 = (xs0 & 31) as u32;
        let maskL: u32 = 0xffffffff >> d1;
        let maskR: u32 = 0xffffffff << ((32 - (xd1 & 31)) % 32);
        let maskM = maskL & maskR;

        let src_start_line = rtSrc.top.wrapping_add(ys0);
        let dest_start_line = yd0;
        let src_offset =
            BitIndexToAlignedUint32(checked_cast_u32(xs0.wrapping_add(rtSrc.left))) as usize;
        assert!(self.stride32() as usize > src_offset);
        let src_size = self.stride32() as usize - src_offset;
        let dest_offset = BitIndexToAlignedUint32(xd0 as u32) as usize;
        assert!(pDst.stride32() as usize > dest_offset);
        let dest_size = pDst.stride32() as usize - dest_offset;
        let line_size = (self.stride32() - BitIndexToAlignedUint32(xs0 as u32)) as usize;

        let src_stride = self.stride_ as usize;
        let dest_stride = pDst.stride_ as usize;
        let src_lines = self.GetLines32(src_start_line, h);
        let dest_lines = pDst.GetLines32Mut(dest_start_line, h);
        assert!(!dest_lines.is_empty());
        // The C++ code walks `src_lines` and `dest_lines` in step until
        // `dest_lines` is empty, and CHECKs if `src_lines` runs out first.
        assert!(src_lines.len() / src_stride >= dest_lines.len() / dest_stride);
        let lines =
            src_lines.chunks_exact(src_stride).zip(dest_lines.chunks_exact_mut(dest_stride));

        enum ComposeToOp {
            kDestAlignedSrcAlignedSrcGreaterThanDest,
            kDestAlignedSrcAlignedSrcLessThanEqualDest,
            kDestAlignedSrcNotAligned,
            kDestNotAlignedSrcGreaterThanDest,
            kDestNotAlignedSrcEqualToDest,
            kDestNotAlignedSrcLessThanDest,
        }

        let compose_to_op;
        if (xd0 & !31) == ((xd1 - 1) & !31) {
            if (xs0 & !31) == ((xs1 - 1) & !31) {
                compose_to_op = if s1 > d1 {
                    ComposeToOp::kDestAlignedSrcAlignedSrcGreaterThanDest
                } else {
                    ComposeToOp::kDestAlignedSrcAlignedSrcLessThanEqualDest
                };
            } else {
                compose_to_op = ComposeToOp::kDestAlignedSrcNotAligned;
            }
        } else {
            if s1 > d1 {
                compose_to_op = ComposeToOp::kDestNotAlignedSrcGreaterThanDest;
            } else if s1 == d1 {
                compose_to_op = ComposeToOp::kDestNotAlignedSrcEqualToDest;
            } else {
                compose_to_op = ComposeToOp::kDestNotAlignedSrcLessThanDest;
            }
        }

        match compose_to_op {
            ComposeToOp::kDestAlignedSrcAlignedSrcGreaterThanDest => {
                let shift = s1 - d1;
                for (src, dest) in lines {
                    let src_val = FromBE32(&src[4 * src_offset..]) << shift;
                    let dest_elem = &mut dest[4 * dest_offset..];
                    ToBE32(dest_elem, DoComposeWithMask(op, src_val, FromBE32(dest_elem), maskM));
                }
                true
            }
            ComposeToOp::kDestAlignedSrcAlignedSrcLessThanEqualDest => {
                let shift = d1 - s1;
                for (src, dest) in lines {
                    let src_val = FromBE32(&src[4 * src_offset..]) >> shift;
                    let dest_elem = &mut dest[4 * dest_offset..];
                    ToBE32(dest_elem, DoComposeWithMask(op, src_val, FromBE32(dest_elem), maskM));
                }
                true
            }
            ComposeToOp::kDestAlignedSrcNotAligned => {
                let shift1 = s1.wrapping_sub(d1);
                let shift2 = 32u32.wrapping_sub(shift1);
                for (src, dest) in lines {
                    let mut src = &src[4 * src_offset..][..4 * src_size];
                    let src_val = (take_first_elem(&mut src) << shift1) | (FromBE32(src) >> shift2);
                    let dest_elem = &mut dest[4 * dest_offset..];
                    ToBE32(dest_elem, DoComposeWithMask(op, src_val, FromBE32(dest_elem), maskM));
                }
                true
            }
            ComposeToOp::kDestNotAlignedSrcGreaterThanDest => {
                let shift1 = s1 - d1;
                let shift2 = 32 - shift1;
                let middle_elem_count = GetMiddleElementCount(xd0, xd1);
                for (src, dest) in lines {
                    let mut src = &src[4 * src_offset..][..4 * src_size];
                    let mut dest = &mut dest[4 * dest_offset..][..4 * dest_size];
                    if d2 != 0 {
                        src = &src[..4 * line_size];
                    }

                    let mut saved_src_elem = take_first_elem(&mut src);
                    if d1 != 0 {
                        let next_src_elem = take_first_elem(&mut src);
                        let src_val = (saved_src_elem << shift1) | (next_src_elem >> shift2);
                        saved_src_elem = next_src_elem;
                        let dest_elem = take_first(&mut dest);
                        ToBE32(
                            dest_elem,
                            DoComposeWithMask(op, src_val, FromBE32(dest_elem), maskL),
                        );
                    }
                    let (zipped_dest, dest_remaining) = dest.split_at_mut(4 * middle_elem_count);
                    for (dest_elem, src_elem) in Zip(zipped_dest, src) {
                        let next_src_elem = FromBE32(src_elem);
                        let src_val = (saved_src_elem << shift1) | (next_src_elem >> shift2);
                        saved_src_elem = next_src_elem;
                        ToBE32(dest_elem, DoCompose(op, src_val, FromBE32(dest_elem)));
                    }
                    if d2 != 0 {
                        src = &src[4 * middle_elem_count..];
                        let mut src_val = saved_src_elem << shift1;
                        if !src.is_empty() {
                            src_val |= FromBE32(src) >> shift2;
                        }
                        let dest_elem = dest_remaining;
                        ToBE32(
                            dest_elem,
                            DoComposeWithMask(op, src_val, FromBE32(dest_elem), maskR),
                        );
                    }
                }
                true
            }
            ComposeToOp::kDestNotAlignedSrcEqualToDest => {
                let middle_elem_count = GetMiddleElementCount(xd0, xd1);
                for (src, dest) in lines {
                    let mut src = &src[4 * src_offset..][..4 * src_size];
                    let mut dest = &mut dest[4 * dest_offset..][..4 * dest_size];
                    if d1 != 0 {
                        let src_val = take_first_elem(&mut src);
                        let dest_elem = take_first(&mut dest);
                        ToBE32(
                            dest_elem,
                            DoComposeWithMask(op, src_val, FromBE32(dest_elem), maskL),
                        );
                    }
                    let (zipped_dest, dest_remaining) = dest.split_at_mut(4 * middle_elem_count);
                    for (dest_elem, src_elem) in Zip(zipped_dest, src) {
                        let src_val = FromBE32(src_elem);
                        ToBE32(dest_elem, DoCompose(op, src_val, FromBE32(dest_elem)));
                    }
                    if d2 != 0 {
                        src = &src[4 * middle_elem_count..];
                        let src_val = FromBE32(src);
                        let dest_elem = dest_remaining;
                        ToBE32(
                            dest_elem,
                            DoComposeWithMask(op, src_val, FromBE32(dest_elem), maskR),
                        );
                    }
                }
                true
            }
            ComposeToOp::kDestNotAlignedSrcLessThanDest => {
                let shift1 = d1 - s1;
                let shift2 = 32 - shift1;
                let middle_elem_count = GetMiddleElementCount(xd0, xd1);
                for (src, dest) in lines {
                    let mut src = &src[4 * src_offset..][..4 * src_size];
                    let mut dest = &mut dest[4 * dest_offset..][..4 * dest_size];
                    if d2 != 0 {
                        src = &src[..4 * line_size];
                    }

                    let mut saved_src_elem = take_first_elem(&mut src);
                    if d1 != 0 {
                        let src_val = saved_src_elem >> shift1;
                        let dest_elem = take_first(&mut dest);
                        ToBE32(
                            dest_elem,
                            DoComposeWithMask(op, src_val, FromBE32(dest_elem), maskL),
                        );
                    }
                    let (zipped_dest, dest_remaining) = dest.split_at_mut(4 * middle_elem_count);
                    for (dest_elem, src_elem) in Zip(zipped_dest, src) {
                        let next_src_elem = FromBE32(src_elem);
                        let src_val = (saved_src_elem << shift2) | (next_src_elem >> shift1);
                        saved_src_elem = next_src_elem;
                        ToBE32(dest_elem, DoCompose(op, src_val, FromBE32(dest_elem)));
                    }
                    if d2 != 0 {
                        src = &src[4 * middle_elem_count..];
                        let mut src_val = saved_src_elem << shift2;
                        if !src.is_empty() {
                            src_val |= FromBE32(src) >> shift1;
                        }
                        let dest_elem = dest_remaining;
                        ToBE32(
                            dest_elem,
                            DoComposeWithMask(op, src_val, FromBE32(dest_elem), maskR),
                        );
                    }
                }
                true
            }
        }
    }
}
