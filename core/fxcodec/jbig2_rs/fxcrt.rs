// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

//! The few bits of core/fxcrt and core/fxcodec that the JBIG2 decoder needs.

use std::ops::{Add, AddAssign, MulAssign, Neg, SubAssign};

/// core/fxcodec/fx_codec_def.h
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum FXCODEC_STATUS {
    kError = -1,
    kFrameReady,
    #[allow(dead_code)]
    kFrameToBeContinued,
    kDecodeReady,
    kDecodeToBeContinued,
    kDecodeFinished,
}

/// core/fxcrt/pauseindicator_iface.h
pub trait PauseIndicatorIface {
    fn NeedToPauseNow(&self) -> bool;
}

/// core/fxcrt/fx_coordinates.h
#[derive(Clone, Copy, Default, Debug)]
pub struct FX_RECT {
    pub left: i32,
    pub top: i32,
    pub right: i32,
    pub bottom: i32,
}

impl FX_RECT {
    pub fn new(left: i32, top: i32, right: i32, bottom: i32) -> Self {
        Self { left, top, right, bottom }
    }
    pub fn Width(&self) -> i32 {
        self.right.wrapping_sub(self.left)
    }
    pub fn Height(&self) -> i32 {
        self.bottom.wrapping_sub(self.top)
    }
}

/// core/fxcrt/fx_ceil_log2.h
pub fn CeilLog2(value: u32) -> u8 {
    let mut temp: u8 = 0;
    while 1u32.wrapping_shl(temp as u32) < value {
        temp += 1;
    }
    temp
}

/// core/fxcrt/fx_ceil_div.h
pub fn CeilDiv_u32(dividend: u32, divisor: u32) -> u32 {
    assert!(divisor > 0);
    let quotient = dividend / divisor;
    if dividend % divisor > 0 {
        quotient + 1
    } else {
        quotient
    }
}

pub fn CeilDiv_i32(dividend: i32, divisor: i32) -> i32 {
    assert!(divisor > 0);
    let quotient = dividend / divisor;
    if dividend % divisor > 0 {
        quotient + 1
    } else {
        quotient
    }
}

/// core/fxcrt/fx_memory.h
pub fn FxAlignToBoundary32(size: i32) -> i32 {
    size.wrapping_add(31) & !31
}

/// core/fxcrt/fx_2d_size.h
pub fn Fx2DSizeOrDie(w: i32, h: i32) -> usize {
    let w = usize::try_from(w).unwrap();
    let h = usize::try_from(h).unwrap();
    w.checked_mul(h).unwrap()
}

/// pdfium::checked_cast<uint32_t>()
pub fn checked_cast_u32(value: i32) -> u32 {
    u32::try_from(value).unwrap()
}

// core/fxcrt/fx_safe_types.h. Like pdfium::CheckedNumeric<>, these compute
// in a wider type, remember if a result did not fit, and stay invalid from
// then on.
macro_rules! fx_safe_type {
    ($name:ident, $t:ty) => {
        #[derive(Clone, Copy, Debug)]
        pub struct $name(Option<$t>);

        impl $name {
            pub fn new<T: TryInto<i64>>(value: T) -> Self {
                Self::from_i64(value.try_into().ok())
            }
            fn from_i64(value: Option<i64>) -> Self {
                Self(value.and_then(|v| <$t>::try_from(v).ok()))
            }
            fn to_i64(self) -> Option<i64> {
                self.0.map(|v| v as i64)
            }
            pub fn IsValid(&self) -> bool {
                self.0.is_some()
            }
            pub fn ValueOrDie(&self) -> $t {
                self.0.unwrap()
            }
        }

        impl Add<$name> for $name {
            type Output = $name;
            fn add(self, rhs: $name) -> $name {
                Self::from_i64(self.to_i64().zip(rhs.to_i64()).and_then(|(a, b)| a.checked_add(b)))
            }
        }

        impl Neg for $name {
            type Output = $name;
            fn neg(self) -> $name {
                Self::from_i64(self.to_i64().and_then(|a| a.checked_neg()))
            }
        }

        fx_safe_type!(@ops $name, i8);
        fx_safe_type!(@ops $name, u8);
        fx_safe_type!(@ops $name, i32);
        fx_safe_type!(@ops $name, u32);
        fx_safe_type!(@ops $name, usize);
    };
    (@ops $name:ident, $rhs:ty) => {
        impl Add<$rhs> for $name {
            type Output = $name;
            fn add(self, rhs: $rhs) -> $name {
                Self::from_i64(
                    self.to_i64().zip(i64::try_from(rhs).ok()).and_then(|(a, b)| a.checked_add(b)),
                )
            }
        }
        impl AddAssign<$rhs> for $name {
            fn add_assign(&mut self, rhs: $rhs) {
                *self = *self + rhs;
            }
        }
        impl SubAssign<$rhs> for $name {
            fn sub_assign(&mut self, rhs: $rhs) {
                *self = Self::from_i64(
                    self.to_i64().zip(i64::try_from(rhs).ok()).and_then(|(a, b)| a.checked_sub(b)),
                );
            }
        }
        impl MulAssign<$rhs> for $name {
            fn mul_assign(&mut self, rhs: $rhs) {
                *self = Self::from_i64(
                    self.to_i64().zip(i64::try_from(rhs).ok()).and_then(|(a, b)| a.checked_mul(b)),
                );
            }
        }
    };
}

fx_safe_type!(FX_SAFE_INT32, i32);
fx_safe_type!(FX_SAFE_UINT32, u32);
