// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FXJS_GC_STACK_PAIR_H_
#define FXJS_GC_STACK_PAIR_H_

#include <stddef.h>

#include <tuple>
#include <type_traits>
#include <utility>

#include "fxjs/gc/stack_vector.h"
#include "v8/include/cppgc/allocation.h"
#include "v8/include/cppgc/macros.h"
#include "v8/include/cppgc/member.h"
#include "v8/include/cppgc/type-traits.h"
#include "v8/include/cppgc/visitor.h"

namespace fxgc {

namespace internal {

template <typename T>
concept HasSetAllocationHandle =
    requires(T& t, cppgc::AllocationHandle& handle) {
      t.SetAllocationHandle(handle);
    };

template <typename T>
void PropagateAllocationHandle(T& item, cppgc::AllocationHandle& handle) {
  if constexpr (HasSetAllocationHandle<T>) {
    item.SetAllocationHandle(handle);
  } else if constexpr (requires {
                         item.first;
                         item.second;
                       }) {
    PropagateAllocationHandle(item.first, handle);
    PropagateAllocationHandle(item.second, handle);
  }
}

}  // namespace internal

// A pair intended for stack allocation or embedding within GC containers.
// Automatically wraps garbage-collected types in cppgc::Member and provides
// native tracing and allocator propagation.
template <typename T1, typename T2>
struct StackPair {
  CPPGC_DISALLOW_NEW();

  static_assert(
      !std::is_pointer_v<T1> ||
          !cppgc::IsGarbageCollectedOrMixinTypeV<std::remove_pointer_t<T1>>,
      "Do not use raw pointers to garbage-collected types as T1; use T");
  static_assert(
      !std::is_pointer_v<T2> ||
          !cppgc::IsGarbageCollectedOrMixinTypeV<std::remove_pointer_t<T2>>,
      "Do not use raw pointers to garbage-collected types as T2; use T");

  using first_type = internal::MemberIfNeeded<T1>;
  using second_type = internal::MemberIfNeeded<T2>;

  StackPair() = default;

  explicit StackPair(cppgc::AllocationHandle& handle) {
    SetAllocationHandle(handle);
  }

  template <typename U1, typename U2>
  StackPair(U1&& f, U2&& s)
      : first(std::forward<U1>(f)), second(std::forward<U2>(s)) {}

  first_type first;
  second_type second;

  void SetAllocationHandle(cppgc::AllocationHandle& handle) {
    internal::PropagateAllocationHandle(first, handle);
    internal::PropagateAllocationHandle(second, handle);
  }

  void Trace(cppgc::Visitor* visitor) const {
    if constexpr (cppgc::IsMemberTypeV<first_type> ||
                  cppgc::internal::IsTraceableV<first_type>) {
      visitor->Trace(first);
    }
    if constexpr (cppgc::IsMemberTypeV<second_type> ||
                  cppgc::internal::IsTraceableV<second_type>) {
      visitor->Trace(second);
    }
  }

  template <size_t I>
  decltype(auto) get() & {
    if constexpr (I == 0) {
      return (first);
    } else {
      return (second);
    }
  }

  template <size_t I>
  decltype(auto) get() const& {
    if constexpr (I == 0) {
      return (first);
    } else {
      return (second);
    }
  }

  template <size_t I>
  decltype(auto) get() && {
    if constexpr (I == 0) {
      return std::move(first);
    } else {
      return std::move(second);
    }
  }
};

template <typename T1, typename T2>
StackPair(T1, T2) -> StackPair<T1, T2>;

}  // namespace fxgc

namespace std {

template <typename T1, typename T2>
struct tuple_size<fxgc::StackPair<T1, T2>> : std::integral_constant<size_t, 2> {
};

template <typename T1, typename T2>
struct tuple_element<0, fxgc::StackPair<T1, T2>> {
  using type = typename fxgc::StackPair<T1, T2>::first_type;
};

template <typename T1, typename T2>
struct tuple_element<1, fxgc::StackPair<T1, T2>> {
  using type = typename fxgc::StackPair<T1, T2>::second_type;
};

}  // namespace std

using fxgc::StackPair;

#endif  // FXJS_GC_STACK_PAIR_H_
