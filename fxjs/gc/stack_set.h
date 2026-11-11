// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FXJS_GC_STACK_SET_H_
#define FXJS_GC_STACK_SET_H_

#include <stddef.h>

#include <algorithm>
#include <functional>
#include <type_traits>
#include <utility>

#include "core/fxcrt/check.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/span.h"
#include "fxjs/gc/stack_vector.h"
#include "v8/include/cppgc/allocation.h"
#include "v8/include/cppgc/macros.h"

namespace fxgc {

// A flat, sorted set intended strictly for stack allocation, backed by
// fxgc::StackVector. Provides O(N) insertion and O(log N) lookup.
// Conservative stack scanning roots the backing store via the underlying
// StackVector.
template <typename Key, typename Compare = std::less<>>
class StackSet {
  CPPGC_DISALLOW_NEW();

 public:
  static_assert(
      !std::is_pointer_v<Key> ||
          !cppgc::IsGarbageCollectedOrMixinTypeV<std::remove_pointer_t<Key>>,
      "Do not use raw pointers to garbage-collected types as Key; use T");
  using key_type = Key;
  using value_type = Key;
  using key_compare = Compare;
  using value_compare = Compare;
  using VectorType = StackVector<Key>;
  using ElementType = typename VectorType::ElementType;
  using iterator = typename VectorType::const_iterator;
  using const_iterator = typename VectorType::const_iterator;

  StackSet() = default;

  explicit StackSet(cppgc::AllocationHandle& handle) : vector_(handle) {}

  StackSet(cppgc::AllocationHandle& handle, size_t initial_capacity)
      : vector_(handle, initial_capacity) {}

  StackSet(const StackSet& other) = default;
  StackSet(StackSet&& other) noexcept = default;
  StackSet& operator=(const StackSet& other) = default;
  StackSet& operator=(StackSet&& other) noexcept = default;
  ~StackSet() = default;

  void SetAllocationHandle(cppgc::AllocationHandle& handle) {
    vector_.SetAllocationHandle(handle);
  }
  cppgc::AllocationHandle* GetAllocationHandle() const {
    return vector_.GetAllocationHandle();
  }

  void Trace(cppgc::Visitor* visitor) const { visitor->Trace(vector_); }

  bool empty() const { return vector_.empty(); }
  size_t size() const { return vector_.size(); }
  size_t capacity() const { return vector_.capacity(); }
  void reserve(size_t capacity) { vector_.reserve(capacity); }
  void clear() { vector_.clear(); }

  pdfium::span<const ElementType> span() const { return vector_.span(); }

  const_iterator begin() const { return vector_.begin(); }
  const_iterator end() const { return vector_.end(); }
  const_iterator cbegin() const { return vector_.cbegin(); }
  const_iterator cend() const { return vector_.cend(); }

  template <typename K>
  const_iterator lower_bound(const K& key) const {
    return std::lower_bound(
        begin(), end(), key,
        [this](const ElementType& elem, const K& k) { return comp_(elem, k); });
  }

  template <typename K>
  const_iterator upper_bound(const K& key) const {
    return std::upper_bound(
        begin(), end(), key,
        [this](const K& k, const ElementType& elem) { return comp_(k, elem); });
  }

  template <typename K>
  const_iterator find(const K& key) const {
    const_iterator it = lower_bound(key);
    if (it != end() && !comp_(key, *it)) {
      return it;
    }
    return end();
  }

  template <typename K>
  bool contains(const K& key) const {
    return find(key) != end();
  }

  template <typename K>
  size_t count(const K& key) const {
    return contains(key) ? 1 : 0;
  }

  std::pair<const_iterator, bool> insert(const ElementType& key) {
    const_iterator it = lower_bound(key);
    if (it != end() && !comp_(key, *it)) {
      return {it, false};
    }
    const size_t index = UNSAFE_BUFFERS(it - begin());
    vector_.insert(index, key);
    return {UNSAFE_BUFFERS(begin() + index), true};
  }

  std::pair<const_iterator, bool> insert(ElementType&& key) {
    const_iterator it = lower_bound(key);
    if (it != end() && !comp_(key, *it)) {
      return {it, false};
    }
    const size_t index = UNSAFE_BUFFERS(it - begin());
    vector_.insert(index, std::move(key));
    return {UNSAFE_BUFFERS(begin() + index), true};
  }

  template <typename U = Key>
    requires(!std::is_same_v<U, ElementType> &&
             std::is_convertible_v<U*, ElementType>)
  std::pair<const_iterator, bool> insert(U* ptr) {
    return insert(ElementType(ptr));
  }

  const_iterator erase(const_iterator it) {
    CHECK(it >= begin() && it < end());
    const size_t index = UNSAFE_BUFFERS(it - begin());
    vector_.erase(index);
    return UNSAFE_BUFFERS(begin() + index);
  }

  template <typename K>
    requires(!std::is_same_v<std::decay_t<K>, const_iterator>)
  size_t erase(const K& key) {
    const_iterator it = find(key);
    if (it == end()) {
      return 0;
    }
    erase(it);
    return 1;
  }

 private:
  VectorType vector_;
  [[no_unique_address]] Compare comp_;
};

}  // namespace fxgc

using fxgc::StackSet;

#endif  // FXJS_GC_STACK_SET_H_
