// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCRT_FX_CEIL_DIV_H_
#define CORE_FXCRT_FX_CEIL_DIV_H_

#include <type_traits>

#include "core/fxcrt/check_op.h"
#include "core/fxcrt/fx_safe_types.h"

namespace fxcrt {

// Returns `dividend` divided by `divisor`, rounded towards positive infinity.
// Unlike the widespread `(dividend + divisor - 1) / divisor` idiom, this can
// never overflow, and it is also correct for negative dividends. `divisor`
// must be positive.
template <typename T>
  requires(std::is_integral_v<T> && !std::is_same_v<T, bool>)
constexpr T CeilDiv(T dividend, T divisor) {
  DCHECK_GT(divisor, T{0});
  // Integer division truncates towards zero, so it only rounds away from
  // positive infinity when there is a positive remainder.
  const T quotient = dividend / divisor;
  return dividend % divisor > T{0} ? static_cast<T>(quotient + 1) : quotient;
}

// Same, but for checked types such as FX_SAFE_UINT32. Rounding up is done
// before the division here, so, as with any other checked arithmetic, the
// result is marked invalid if it does not fit in `T`.
template <typename T>
  requires(std::is_integral_v<T> && !std::is_same_v<T, bool>)
constexpr pdfium::CheckedNumeric<T> CeilDiv(pdfium::CheckedNumeric<T> dividend,
                                            T divisor) {
  DCHECK_GT(divisor, T{0});
  return (dividend + (divisor - 1)) / divisor;
}

}  // namespace fxcrt

#endif  // CORE_FXCRT_FX_CEIL_DIV_H_
