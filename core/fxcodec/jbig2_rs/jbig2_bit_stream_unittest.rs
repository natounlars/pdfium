// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

use crate::jbig2_bit_stream::CJBig2_BitStream;

#[test]
fn ReadNBits() {
    let kData: [u8; 1] = [0xb1]; // 10110001
    let mut stream = CJBig2_BitStream::new(&kData, 0);

    let mut val1: u32 = 0;
    assert_eq!(0, stream.readNBits(1, &mut val1));
    assert_eq!(1, val1);

    let mut val2: i32 = 0;
    assert_eq!(0, stream.readNBits_i32(1, &mut val2));
    assert_eq!(0, val2);

    assert_eq!(0, stream.readNBits_i32(2, &mut val2));
    assert_eq!(3, val2);

    assert_eq!(0, stream.readNBits_i32(4, &mut val2));
    assert_eq!(1, val2);
}

#[test]
fn ReadNBitsLargerThenData() {
    let kData: [u8; 1] = [0xb1]; // 10110001
    let mut stream = CJBig2_BitStream::new(&kData, 42);

    let mut val1: u32 = 0;
    assert_eq!(0, stream.readNBits(10, &mut val1));
    assert_eq!(0xb1, val1);
}

#[test]
fn ReadNBitsNullStream() {
    let mut stream = CJBig2_BitStream::new(&[], 0);

    let mut val1: u32 = 0;
    assert_eq!(-1, stream.readNBits(1, &mut val1));

    let mut val2: i32 = 0;
    assert_eq!(-1, stream.readNBits_i32(2, &mut val2));
}

#[test]
fn ReadNBitsOutOfBounds() {
    let kData: [u8; 1] = [0xb1]; // 10110001
    let mut stream = CJBig2_BitStream::new(&kData, 42);

    let mut val1: u32 = 0;
    assert_eq!(0, stream.readNBits(8, &mut val1));

    let mut val2: i32 = 0;
    assert_eq!(-1, stream.readNBits_i32(2, &mut val2));
}

#[test]
fn ReadNBitsWhereNIs36() {
    let kData: [u8; 5] = [0xb0, 0x01, 0x00, 0x00, 0x40];
    let mut stream = CJBig2_BitStream::new(&kData, 42);

    // This will shift off the top two bits and they end up lost.
    let mut val1: u32 = 0;
    assert_eq!(0, stream.readNBits(34, &mut val1));
    assert_eq!(0xc0040001, val1);
}
