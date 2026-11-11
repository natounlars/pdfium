// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FXJS_GC_STACK_VECTOR_H_
#define FXJS_GC_STACK_VECTOR_H_

#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <new>
#include <type_traits>
#include <utility>

#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_safe_types.h"
#include "core/fxcrt/span.h"
#include "v8/include/cppgc/allocation.h"
#include "v8/include/cppgc/garbage-collected.h"
#include "v8/include/cppgc/macros.h"
#include "v8/include/cppgc/member.h"
#include "v8/include/cppgc/type-traits.h"
#include "v8/include/cppgc/visitor.h"

namespace fxgc {

namespace internal {

template <typename T>
using MemberIfNeeded =
    std::conditional_t<cppgc::IsGarbageCollectedOrMixinTypeV<T>,
                       cppgc::Member<T>,
                       T>;

}  // namespace internal

template <typename T>
class alignas(alignof(T) > alignof(void*) ? alignof(T) : alignof(void*))
    StackVectorBacking final
    : public cppgc::GarbageCollected<StackVectorBacking<T>> {
 public:
  static StackVectorBacking* Create(cppgc::AllocationHandle& handle,
                                    size_t capacity) {
    if (capacity == 0) {
      return nullptr;
    }
    FX_SAFE_SIZE_T safe_bytes = capacity;
    safe_bytes *= sizeof(T);
    const uint32_t bytes = safe_bytes.ValueOrDie<uint32_t>();
    return cppgc::MakeGarbageCollected<StackVectorBacking<T>>(
        handle, cppgc::AdditionalBytes(bytes), capacity);
  }

  explicit StackVectorBacking(size_t capacity) : capacity_(capacity) {}
  ~StackVectorBacking() = default;

  void Trace(cppgc::Visitor* visitor) const {
    if constexpr (cppgc::IsMemberTypeV<T> || cppgc::internal::IsTraceableV<T>) {
      for (const auto& item : span()) {
        visitor->Trace(item);
      }
    }
  }

  pdfium::span<T> span() {
    return UNSAFE_BUFFERS(pdfium::span(reinterpret_cast<T*>(this + 1), size_));
  }
  pdfium::span<const T> span() const {
    return UNSAFE_BUFFERS(
        pdfium::span(reinterpret_cast<const T*>(this + 1), size_));
  }

  pdfium::span<T> capacity_span() {
    return UNSAFE_BUFFERS(
        pdfium::span(reinterpret_cast<T*>(this + 1), capacity_));
  }
  pdfium::span<const T> capacity_span() const {
    return UNSAFE_BUFFERS(
        pdfium::span(reinterpret_cast<const T*>(this + 1), capacity_));
  }

  size_t capacity() const { return capacity_; }
  size_t size() const { return size_; }
  void set_size(size_t s) {
    CHECK_LE(s, capacity_);
    size_ = s;
  }

 private:
  const size_t capacity_;
  size_t size_ = 0;
};

// A vector intended strictly for stack allocation that stores its elements in
// a garbage-collected backing object on the cppgc heap.
// Conservative stack scanning roots the backing via the raw `backing_` pointer,
// avoiding the need for `cppgc::Persistent` handles on the stack.
template <typename T>
class StackVector {
  CPPGC_DISALLOW_NEW();

 public:
  static_assert(
      !std::is_pointer_v<T> ||
          !cppgc::IsGarbageCollectedOrMixinTypeV<std::remove_pointer_t<T>>,
      "Do not use raw pointers to garbage-collected types; use Member<>");

  using ElementType = internal::MemberIfNeeded<T>;
  using BackingType = StackVectorBacking<ElementType>;

  StackVector() = default;

  explicit StackVector(cppgc::AllocationHandle& handle) : handle_(&handle) {}

  StackVector(cppgc::AllocationHandle& handle, size_t initial_capacity)
      : handle_(&handle) {
    reserve(initial_capacity);
  }

  StackVector(const StackVector& other) : handle_(other.handle_) {
    if (other.size() > 0) {
      reserve(other.size());
      for (const auto& item : other.span()) {
        push_back(item);
      }
    }
  }

  StackVector(StackVector&& other) noexcept
      : handle_(other.handle_), backing_(other.backing_) {
    other.backing_ = nullptr;
  }

  StackVector& operator=(const StackVector& other) {
    if (this != &other) {
      clear();
      handle_ = other.handle_;
      if (other.size() > 0) {
        reserve(other.size());
        for (const auto& item : other.span()) {
          push_back(item);
        }
      }
    }
    return *this;
  }

  StackVector& operator=(StackVector&& other) noexcept {
    if (this != &other) {
      clear();
      handle_ = other.handle_;
      backing_ = other.backing_;
      other.backing_ = nullptr;
    }
    return *this;
  }

  ~StackVector() { clear(); }

  void SetAllocationHandle(cppgc::AllocationHandle& handle) {
    handle_ = &handle;
  }
  cppgc::AllocationHandle* GetAllocationHandle() const { return handle_; }

  void Trace(cppgc::Visitor* visitor) const { visitor->Trace(backing_); }

  void clear() {
    if (backing_) {
      if constexpr (!std::is_trivially_destructible_v<ElementType>) {
        for (auto& item : backing_->span()) {
          item.~ElementType();
        }
      }
      backing_->set_size(0);
    }
  }

  void reserve(size_t new_capacity) {
    if (new_capacity <= capacity()) {
      return;
    }
    CHECK(handle_);
    auto* new_backing = BackingType::Create(*handle_, new_capacity);
    if (backing_) {
      const size_t current_size = backing_->size();
      for (size_t i = 0; i < current_size; ++i) {
        new (&new_backing->capacity_span()[i])
            ElementType(std::move(backing_->span()[i]));
        if constexpr (!std::is_trivially_destructible_v<ElementType>) {
          backing_->span()[i].~ElementType();
        }
      }
      new_backing->set_size(current_size);
    }
    backing_ = new_backing;
  }

  void resize(size_t new_size) {
    const size_t current_size = size();
    if (new_size < current_size) {
      if constexpr (!std::is_trivially_destructible_v<ElementType>) {
        for (size_t i = new_size; i < current_size; ++i) {
          backing_->span()[i].~ElementType();
        }
      }
      backing_->set_size(new_size);
      return;
    }
    if (new_size > current_size) {
      reserve(new_size);
      for (size_t i = current_size; i < new_size; ++i) {
        new (&backing_->capacity_span()[i]) ElementType();
      }
      backing_->set_size(new_size);
    }
  }

  void resize(size_t new_size, const ElementType& val) {
    const size_t current_size = size();
    if (new_size < current_size) {
      for (size_t i = new_size; i < current_size; ++i) {
        backing_->span()[i].~ElementType();
      }
      backing_->set_size(new_size);
      return;
    }
    if (new_size > current_size) {
      reserve(new_size);
      for (size_t i = current_size; i < new_size; ++i) {
        new (&backing_->capacity_span()[i]) ElementType(val);
      }
      backing_->set_size(new_size);
    }
  }

  void push_back(const ElementType& val) {
    ReserveForAppend(1);
    const size_t current_size = size();
    new (&backing_->capacity_span()[current_size]) ElementType(val);
    backing_->set_size(current_size + 1);
  }

  void push_back(ElementType&& val) {
    ReserveForAppend(1);
    const size_t current_size = size();
    new (&backing_->capacity_span()[current_size]) ElementType(std::move(val));
    backing_->set_size(current_size + 1);
  }

  template <typename U = T>
    requires(!std::is_same_v<U, ElementType> &&
             std::is_convertible_v<U*, ElementType>)
  void push_back(U* ptr) {
    push_back(ElementType(ptr));
  }

  template <typename... Args>
  ElementType& emplace_back(Args&&... args) {
    ReserveForAppend(1);
    const size_t current_size = size();
    ElementType* slot = &backing_->capacity_span()[current_size];
    new (slot) ElementType(std::forward<Args>(args)...);
    backing_->set_size(current_size + 1);
    return *slot;
  }

  void pop_back() {
    CHECK(!empty());
    const size_t new_size = size() - 1;
    backing_->span()[new_size].~ElementType();
    backing_->set_size(new_size);
  }

  ElementType& operator[](size_t index) {
    CHECK_LT(index, size());
    return backing_->span()[index];
  }

  const ElementType& operator[](size_t index) const {
    CHECK_LT(index, size());
    return backing_->span()[index];
  }

  ElementType& front() {
    CHECK(!empty());
    return backing_->span().front();
  }

  const ElementType& front() const {
    CHECK(!empty());
    return backing_->span().front();
  }

  ElementType& back() {
    CHECK(!empty());
    return backing_->span().back();
  }

  const ElementType& back() const {
    CHECK(!empty());
    return backing_->span().back();
  }

  ElementType* data() { return backing_ ? backing_->span().data() : nullptr; }
  const ElementType* data() const {
    return backing_ ? backing_->span().data() : nullptr;
  }

  pdfium::span<ElementType> span() {
    return backing_ ? backing_->span() : pdfium::span<ElementType>();
  }

  pdfium::span<const ElementType> span() const {
    return backing_ ? backing_->span() : pdfium::span<const ElementType>();
  }

  operator pdfium::span<ElementType>() { return span(); }
  operator pdfium::span<const ElementType>() const { return span(); }

  using iterator = typename pdfium::span<ElementType>::iterator;
  using const_iterator = typename pdfium::span<const ElementType>::iterator;

  size_t size() const { return backing_ ? backing_->size() : 0; }
  bool empty() const { return size() == 0; }
  size_t capacity() const { return backing_ ? backing_->capacity() : 0; }

  iterator begin() { return span().begin(); }
  iterator end() { return span().end(); }
  const_iterator begin() const { return span().begin(); }
  const_iterator end() const { return span().end(); }
  const_iterator cbegin() const { return span().cbegin(); }
  const_iterator cend() const { return span().cend(); }

  iterator insert(size_t index, const ElementType& val) {
    CHECK_LE(index, size());
    ReserveForAppend(1);
    const size_t current_size = size();
    if (index == current_size) {
      new (&backing_->capacity_span()[current_size]) ElementType(val);
      backing_->set_size(current_size + 1);
      return UNSAFE_BUFFERS(begin() + index);
    }
    new (&backing_->capacity_span()[current_size])
        ElementType(std::move(backing_->span()[current_size - 1]));
    for (size_t i = current_size - 1; i > index; --i) {
      backing_->span()[i] = std::move(backing_->span()[i - 1]);
    }
    backing_->span()[index] = val;
    backing_->set_size(current_size + 1);
    return UNSAFE_BUFFERS(begin() + index);
  }

  iterator insert(size_t index, ElementType&& val) {
    CHECK_LE(index, size());
    ReserveForAppend(1);
    const size_t current_size = size();
    if (index == current_size) {
      new (&backing_->capacity_span()[current_size])
          ElementType(std::move(val));
      backing_->set_size(current_size + 1);
      return UNSAFE_BUFFERS(begin() + index);
    }
    new (&backing_->capacity_span()[current_size])
        ElementType(std::move(backing_->span()[current_size - 1]));
    for (size_t i = current_size - 1; i > index; --i) {
      backing_->span()[i] = std::move(backing_->span()[i - 1]);
    }
    backing_->span()[index] = std::move(val);
    backing_->set_size(current_size + 1);
    return UNSAFE_BUFFERS(begin() + index);
  }

  iterator insert(const_iterator it, const ElementType& val) {
    CHECK(it >= begin() && it <= end());
    const size_t index = UNSAFE_BUFFERS(it - begin());
    return insert(index, val);
  }

  iterator insert(const_iterator it, ElementType&& val) {
    CHECK(it >= begin() && it <= end());
    const size_t index = UNSAFE_BUFFERS(it - begin());
    return insert(index, std::move(val));
  }

  template <typename U = T>
    requires(!std::is_same_v<U, ElementType> &&
             std::is_convertible_v<U*, ElementType>)
  iterator insert(size_t index, U* ptr) {
    return insert(index, ElementType(ptr));
  }

  template <typename U = T>
    requires(!std::is_same_v<U, ElementType> &&
             std::is_convertible_v<U*, ElementType>)
  iterator insert(const_iterator it, U* ptr) {
    return insert(it, ElementType(ptr));
  }

  iterator erase(size_t index) {
    CHECK_LT(index, size());
    const size_t current_size = size();
    for (size_t i = index; i + 1 < current_size; ++i) {
      backing_->span()[i] = std::move(backing_->span()[i + 1]);
    }
    pop_back();
    return UNSAFE_BUFFERS(begin() + index);
  }

  iterator erase(const_iterator it) {
    CHECK(it >= begin() && it < end());
    const size_t index = UNSAFE_BUFFERS(it - begin());
    return erase(index);
  }

 private:
  void ReserveForAppend(size_t count) {
    FX_SAFE_SIZE_T new_size = size();
    new_size += count;
    const size_t required = new_size.ValueOrDie();
    if (required <= capacity()) {
      return;
    }
    FX_SAFE_SIZE_T doubled = capacity();
    doubled *= 2;
    const size_t doubled_val = doubled.ValueOrDefault(required);
    const size_t new_capacity =
        std::max(std::max(size_t{4}, doubled_val), required);
    reserve(new_capacity);
  }

  cppgc::AllocationHandle* handle_ = nullptr;
  cppgc::Member<BackingType> backing_;
};

}  // namespace fxgc

using fxgc::StackVector;
using fxgc::StackVectorBacking;

#endif  // FXJS_GC_STACK_VECTOR_H_
