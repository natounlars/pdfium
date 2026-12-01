// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCRT_TRY_CAST_H_
#define CORE_FXCRT_TRY_CAST_H_

#include <limits>
#include <optional>
#include <type_traits>

#include "core/fxcrt/numerics/safe_conversions.h"

namespace pdfium {

// try_cast<> is analogous to checked_cast<> for numeric types, except that
// it returns std::nullopt instead of CHECKing when the specified numeric
// conversion would overflow or underflow. NaN source will always return
// std::nullopt.
template <typename Dst, typename Src>
  requires(internal::IsNumeric<Src> && std::is_arithmetic_v<Dst> &&
           std::numeric_limits<Dst>::lowest() < std::numeric_limits<Dst>::max())
constexpr std::optional<Dst> try_cast(Src value) {
  if (IsValueInRangeForNumericType<Dst>(value)) [[likely]] {
    return static_cast<Dst>(static_cast<internal::UnderlyingType<Src>>(value));
  }
  return std::nullopt;
}

}  // namespace pdfium

#endif  // CORE_FXCRT_TRY_CAST_H_
