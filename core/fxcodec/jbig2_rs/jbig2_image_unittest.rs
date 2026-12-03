// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// TODO(tsepez) this requires a lot more testing.

use crate::jbig2_image::{CJBig2_Image, CJBig2_ImageBase};

const kWidthPixels: i32 = 80;
const kWidthBytes: i32 = 10;
const kStrideBytes: i32 = kWidthBytes + 2; // For testing stride != width.
const kHeightLines: i32 = 20;
const kLargerHeightLines: i32 = 100;
const kTooLargeHeightLines: i32 = 40000000;

const kBufSize: usize = (kHeightLines * kStrideBytes) as usize;

#[track_caller]
fn CheckImageEq(img1: &CJBig2_ImageBase, img2: &CJBig2_ImageBase) {
    assert_eq!(img1.width(), img2.width());
    assert_eq!(img1.height(), img2.height());
    for y in 0..img1.height() {
        let img1_line = img1.GetLine(y);
        let img2_line = img2.GetLine(y);
        for x in 0..img1.width() {
            assert_eq!(img1.GetPixel(x, img1_line), img2.GetPixel(x, img2_line), " at {x} {y}");
        }
    }
}

#[test]
fn EmptyImage() {
    let mut empty = CJBig2_Image::new(0, 0);
    assert_eq!(empty.width(), 0);
    assert_eq!(empty.height(), 0);

    // Out-of-bounds GetLine() returns empty.
    let line0 = empty.GetLine(0);
    let line1 = empty.GetLine(1);
    assert!(line0.empty());
    assert!(line1.empty());
    assert!(empty.GetLineSpan(0).is_empty());
    assert!(empty.GetLineSpan(1).is_empty());

    // Out-of-bounds SetPixel() is silent no-op.
    empty.SetPixel(0, line0, 1);
    empty.SetPixel(1, line1, 1);

    // Out-of-bounds GetPixel returns 0.
    assert_eq!(empty.GetPixel(0, line0), 0);
    assert_eq!(empty.GetPixel(1, line1), 0);
}

#[test]
fn JBig2ImageCreate() {
    let mut img = CJBig2_Image::new(kWidthPixels, kHeightLines);
    assert_eq!(kWidthPixels, img.width());
    assert_eq!(kHeightLines, img.height());
    let line0 = img.GetLine(0);
    assert_eq!(0, img.GetPixel(0, line0));
    assert_eq!(kStrideBytes as usize, img.GetLineSpan(0).len());
    assert_eq!(0, img.GetLineSpan(0)[0]);
    let line_last = img.GetLine(kHeightLines - 1);
    assert_eq!(kStrideBytes as usize, img.GetLineSpan(kHeightLines - 1).len());
    assert_eq!(0, img.GetLineSpan(kHeightLines - 1)[(kWidthBytes - 1) as usize]);

    img.SetPixel(0, line0, 1);
    img.SetPixel(kWidthPixels - 1, line_last, 1);
    assert_eq!(1, img.GetPixel(0, line0));
    assert_eq!(1, img.GetPixel(kWidthPixels - 1, line_last));
    assert_eq!(0x80, img.GetLineSpan(0)[0]);
    assert_eq!(0x01, img.GetLineSpan(kHeightLines - 1)[(kWidthBytes - 1) as usize]);

    // Out-of-bounds SetPixel() is silent no-op.
    let line1 = img.GetLine(1);
    img.SetPixel(-1, line1, 1);
    let line_oob = img.GetLine(kHeightLines);
    img.SetPixel(kWidthPixels, line_oob, 1);

    // Out-of-bounds GetPixel returns 0.
    assert_eq!(0, img.GetPixel(-1, img.GetLine(-1)));
    assert_eq!(0, img.GetPixel(kWidthPixels, img.GetLine(kHeightLines)));

    // Out-of-bounds GetLine() returns empty.
    assert!(img.GetLine(-1).empty());
    assert!(img.GetLine(kHeightLines).empty());
    assert!(img.GetLineSpan(-1).is_empty());
    assert!(img.GetLineSpan(kHeightLines).is_empty());
}

#[test]
fn JBig2ImageCreateTooBig() {
    let img = CJBig2_Image::new(kWidthPixels, kTooLargeHeightLines);
    assert_eq!(0, img.width());
    assert_eq!(0, img.height());
    assert!(!img.has_data());
    assert!(img.span().is_empty());
}

#[test]
fn JBig2ImageCreateExternal() {
    let mut buf = [0u8; kBufSize];
    let mut img =
        CJBig2_ImageBase::new_with_buffer(kWidthPixels, kHeightLines, kStrideBytes, &mut buf);
    let line0 = img.GetLine(0);
    let line_last = img.GetLine(kHeightLines - 1);
    img.SetPixel(0, line0, 1);
    img.SetPixel(kWidthPixels - 1, line_last, 0);
    assert_eq!(kWidthPixels, img.width());
    assert_eq!(kHeightLines, img.height());
    assert_eq!(1, img.GetPixel(0, line0));
    assert_eq!(0, img.GetPixel(kWidthPixels - 1, line_last));
}

#[test]
fn JBig2ImageCreateExternalTooBig() {
    let mut buf = [0u8; kBufSize];
    let img = CJBig2_ImageBase::new_with_buffer(
        kWidthPixels,
        kTooLargeHeightLines,
        kStrideBytes,
        &mut buf,
    );
    assert_eq!(0, img.width());
    assert_eq!(0, img.height());
    assert!(!img.has_data());
    assert!(img.span().is_empty());
}

#[test]
fn JBig2ImageCreateExternalSizeButNoData() {
    let img = CJBig2_ImageBase::new_with_buffer(kWidthPixels, kHeightLines, kStrideBytes, &mut []);
    assert_eq!(0, img.width());
    assert_eq!(0, img.height());
    assert!(!img.has_data());
    assert!(img.span().is_empty());
}

#[test]
fn JBig2ImageCreateExternalBadStride() {
    let mut buf = [0u8; kBufSize];
    let img = CJBig2_ImageBase::new_with_buffer(
        kWidthPixels,
        kTooLargeHeightLines,
        kStrideBytes - 1,
        &mut buf,
    );
    assert_eq!(0, img.width());
    assert_eq!(0, img.height());
    assert!(!img.has_data());
    assert!(img.span().is_empty());
}

#[test]
fn JBig2ImageExpand() {
    let mut img = CJBig2_Image::new(kWidthPixels, kHeightLines);
    let mut line0 = img.GetLine(0);
    let mut line_last = img.GetLine(kHeightLines - 1);
    img.SetPixel(0, line0, 1);
    img.SetPixel(kWidthPixels - 1, line_last, 0);
    img.Expand(kLargerHeightLines, true);
    assert_eq!(kWidthPixels, img.width());
    assert_eq!(kLargerHeightLines, img.height());
    line0 = img.GetLine(0);
    line_last = img.GetLine(kHeightLines - 1);
    assert_eq!(1, img.GetPixel(0, line0));
    assert_eq!(0, img.GetPixel(kWidthPixels - 1, line_last));
    assert_eq!(1, img.GetPixel(kWidthPixels - 1, img.GetLine(kLargerHeightLines - 1)));
}

#[test]
fn JBig2ImageExpandTooBig() {
    let mut img = CJBig2_Image::new(kWidthPixels, kHeightLines);
    let mut line0 = img.GetLine(0);
    let mut line_last = img.GetLine(kHeightLines - 1);
    img.SetPixel(0, line0, 1);
    img.SetPixel(kWidthPixels - 1, line_last, 0);
    img.Expand(kTooLargeHeightLines, true);
    assert_eq!(kWidthPixels, img.width());
    assert_eq!(kHeightLines, img.height());
    line0 = img.GetLine(0);
    line_last = img.GetLine(kHeightLines - 1);
    assert_eq!(1, img.GetPixel(0, line0));
    assert_eq!(0, img.GetPixel(kWidthPixels - 1, line_last));
}

#[test]
fn JBig2ImageExpandExternal() {
    let mut buf = [0u8; kBufSize];
    let mut img =
        CJBig2_ImageBase::new_with_buffer(kWidthPixels, kHeightLines, kStrideBytes, &mut buf);
    let mut line0 = img.GetLine(0);
    let mut line_last = img.GetLine(kHeightLines - 1);
    img.SetPixel(0, line0, 1);
    img.SetPixel(kWidthPixels - 1, line_last, 0);
    img.Expand(kLargerHeightLines, true);
    assert_eq!(kWidthPixels, img.width());
    assert_eq!(kLargerHeightLines, img.height());
    line0 = img.GetLine(0);
    line_last = img.GetLine(kHeightLines - 1);
    assert_eq!(1, img.GetPixel(0, line0));
    assert_eq!(0, img.GetPixel(kWidthPixels - 1, line_last));
    assert_eq!(1, img.GetPixel(kWidthPixels - 1, img.GetLine(kLargerHeightLines - 1)));
}

#[test]
fn JBig2ImageExpandExternalTooBig() {
    let mut buf = [0u8; kBufSize];
    let mut img =
        CJBig2_ImageBase::new_with_buffer(kWidthPixels, kHeightLines, kStrideBytes, &mut buf);
    let mut line0 = img.GetLine(0);
    let mut line_last = img.GetLine(kHeightLines - 1);
    img.SetPixel(0, line0, 1);
    img.SetPixel(kWidthPixels - 1, line_last, 0);
    img.Expand(kTooLargeHeightLines, true);
    assert_eq!(kWidthPixels, img.width());
    assert_eq!(kHeightLines, img.height());
    line0 = img.GetLine(0);
    line_last = img.GetLine(kHeightLines - 1);
    assert_eq!(1, img.GetPixel(0, line0));
    assert_eq!(0, img.GetPixel(kWidthPixels - 1, line_last));
}

#[test]
fn JBig2EmptyImage() {
    let empty = Box::new(CJBig2_Image::new(0, 0));

    // Empty subimage.
    let sub1 = empty.SubImage(0, 0, 0, 0);
    assert_eq!(sub1.width(), 0);
    assert_eq!(sub1.height(), 0);

    // Larger dimensions are zero-padded.
    let mut sub2 = empty.SubImage(0, 0, 1, 1);
    assert_eq!(1, sub2.width());
    assert_eq!(1, sub2.height());
    assert_eq!(0, sub2.GetPixel(0, sub2.GetLine(0)));

    // Bad dimensions give an empty image.
    sub2 = empty.SubImage(0, 0, -1, -1);
    assert_eq!(sub2.width(), 0);
    assert_eq!(sub2.height(), 0);

    // Bad offsets zero pad the image.
    let mut sub3 = empty.SubImage(-1, -1, 2, 2);
    assert_eq!(sub3.width(), 2);
    assert_eq!(sub3.height(), 2);

    // Bad dimensions and bad offsets give an empty image.
    sub3 = empty.SubImage(-1, -1, -100, -100);
    assert_eq!(sub3.width(), 0);
    assert_eq!(sub3.height(), 0);
}

#[test]
fn JBig2SubImage() {
    // 1-px wide rectangle in image.
    #[rustfmt::skip]
    let mut pattern: [u8; 40] = [
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x01, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x01, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x01, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ];
    // The C++ test has two images share `pattern`.
    let mut pattern_copy = pattern;

    // 1-px wide rectangle in image, offset 2 in x.
    #[rustfmt::skip]
    let mut pattern20: [u8; 40] = [
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x07, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x04, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x07, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ];

    // 1-px wide rectangle in image, offset 2 in x and y, padded.
    #[rustfmt::skip]
    let mut pattern22: [u8; 40] = [
        0x00, 0x04, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x07, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ];

    // 1-px wide rectangle in image, offset 16 in x, 1 in y, padded.
    #[rustfmt::skip]
    let mut pattern161: [u8; 40] = [
        0xff, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xff, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ];

    // Image size a nice clean power of two.
    let img32 = Box::new(CJBig2_ImageBase::new_with_buffer(32, 5, 8, &mut pattern));

    // Image size not a nice clean value.
    let img37 = Box::new(CJBig2_ImageBase::new_with_buffer(37, 5, 8, &mut pattern_copy));

    // Expected results to check against.
    let expected20 = Box::new(CJBig2_ImageBase::new_with_buffer(30, 5, 8, &mut pattern20));
    let expected22 = Box::new(CJBig2_ImageBase::new_with_buffer(30, 5, 8, &mut pattern22));
    let expected161 = Box::new(CJBig2_ImageBase::new_with_buffer(25, 5, 8, &mut pattern161));
    let expected_zeros = Box::new(CJBig2_Image::new(32, 5));

    // Empty subimage.
    let mut sub = img32.SubImage(0, 0, 0, 0);
    assert_eq!(sub.width(), 0);
    assert_eq!(sub.height(), 0);

    // Full sub-image.
    sub = img32.SubImage(0, 0, 32, 5);
    assert_eq!(sub.width(), 32);
    assert_eq!(sub.height(), 5);
    CheckImageEq(&img32, &sub);

    sub = img37.SubImage(0, 0, 32, 5);
    assert_eq!(sub.width(), 32);
    assert_eq!(sub.height(), 5);
    CheckImageEq(&img32, &sub);

    // Actual bit manipulations.
    sub = img32.SubImage(2, 0, 30, 5);
    CheckImageEq(&expected20, &sub);

    sub = img37.SubImage(2, 2, 30, 5);
    CheckImageEq(&expected22, &sub);

    // Fast path.
    sub = img37.SubImage(16, 1, 25, 5);
    CheckImageEq(&expected161, &sub);

    // Aligned Sub-image including cruft in stride beyond width.
    sub = img37.SubImage(32, 0, 32, 5);
    CheckImageEq(&expected_zeros, &sub);

    // Sub-image waaaaay beyond width.
    sub = img37.SubImage(2000, 0, 32, 5);
    CheckImageEq(&expected_zeros, &sub);

    // Sub-image waaaaay beyond height.
    sub = img37.SubImage(0, 2000, 32, 5);
    CheckImageEq(&expected_zeros, &sub);

    // Sub-image with negative x offset.
    sub = img37.SubImage(-1, 0, 32, 5);
    CheckImageEq(&expected_zeros, &sub);

    // Sub-image with negative y offset.
    sub = img37.SubImage(0, -1, 32, 5);
    CheckImageEq(&expected_zeros, &sub);

    // Sub-image with negative width.
    sub = img37.SubImage(-1, 0, 32, 5);
    CheckImageEq(&expected_zeros, &sub);

    // Sub-image with negative height.
    sub = img37.SubImage(0, -1, 32, 5);
    CheckImageEq(&expected_zeros, &sub);

    // Sub-image wider than original.
    sub = img37.SubImage(0, 0, 128, 5);
    assert_eq!(128, sub.width());
    assert_eq!(5, sub.height());

    // Sub-image higher than original.
    sub = img37.SubImage(0, 0, 32, 40);
    assert_eq!(32, sub.width());
    assert_eq!(40, sub.height());
}

#[test]
fn JBig2CopyLine() {
    // Horizontal line in image.
    #[rustfmt::skip]
    let mut pattern: [u8; 24] = [
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x01, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ];

    #[rustfmt::skip]
    let mut expected_pattern: [u8; 24] = [
        0x00, 0x01, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ];

    let mut img = Box::new(CJBig2_ImageBase::new_with_buffer(37, 3, 8, &mut pattern));
    let expected = Box::new(CJBig2_ImageBase::new_with_buffer(37, 3, 8, &mut expected_pattern));

    // Shuffle.
    img.CopyLine(img.GetLine(2), img.GetLine(1));
    img.CopyLine(img.GetLine(1), img.GetLine(0));
    img.CopyLine(img.GetLine(0), img.GetLine(2));

    // Clear top line via invalid |from| offset.
    img.CopyLine(img.GetLine(2), img.GetLine(3));

    // Copies with invalid |to|s don't mess with things.
    img.CopyLine(img.GetLine(-1), img.GetLine(0));
    img.CopyLine(img.GetLine(4), img.GetLine(0));
    img.CopyLine(img.GetLine(-1), img.GetLine(-1));
    img.CopyLine(img.GetLine(4), img.GetLine(4));

    CheckImageEq(&expected, &img);
}
