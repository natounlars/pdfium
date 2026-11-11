// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FXJS_GC_STACK_MAP_H_
#define FXJS_GC_STACK_MAP_H_

#include <stddef.h>

#include <algorithm>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

#include "core/fxcrt/check.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/span.h"
#include "fxjs/gc/stack_pair.h"
#include "fxjs/gc/stack_vector.h"
#include "v8/include/cppgc/allocation.h"
#include "v8/include/cppgc/macros.h"
#include "v8/include/cppgc/member.h"
#include "v8/include/cppgc/type-traits.h"
#include "v8/include/cppgc/visitor.h"

namespace fxgc {

// A flat, sorted map intended strictly for stack allocation, backed by
// fxgc::StackVector. Provides O(N) insertion and O(log N) lookup.
// Conservative stack scanning roots the backing store via the underlying
// StackVector.
template <typename Key, typename Value, typename Compare = std::less<>>
class StackMap {
  CPPGC_DISALLOW_NEW();

 public:
  static_assert(
      !std::is_pointer_v<Key> ||
          !cppgc::IsGarbageCollectedOrMixinTypeV<std::remove_pointer_t<Key>>,
      "Do not use raw pointers to garbage-collected types as Key; use T");
  static_assert(
      !std::is_pointer_v<Value> ||
          !cppgc::IsGarbageCollectedOrMixinTypeV<std::remove_pointer_t<Value>>,
      "Do not use raw pointers to garbage-collected types as Value; use T");

  using key_type = Key;
  using mapped_type = Value;
  using key_compare = Compare;
  using Entry = StackPair<Key, Value>;
  using KeyType = typename Entry::first_type;
  using ValueType = typename Entry::second_type;
  using VectorType = StackVector<Entry>;
  using iterator = typename VectorType::iterator;
  using const_iterator = typename VectorType::const_iterator;

  StackMap() = default;

  explicit StackMap(cppgc::AllocationHandle& handle) : vector_(handle) {}

  StackMap(cppgc::AllocationHandle& handle, size_t initial_capacity)
      : vector_(handle, initial_capacity) {}

  StackMap(const StackMap& other) = default;
  StackMap(StackMap&& other) noexcept = default;
  StackMap& operator=(const StackMap& other) = default;
  StackMap& operator=(StackMap&& other) noexcept = default;
  ~StackMap() = default;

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

  pdfium::span<Entry> span() { return vector_.span(); }
  pdfium::span<const Entry> span() const { return vector_.span(); }

  iterator begin() { return vector_.begin(); }
  iterator end() { return vector_.end(); }
  const_iterator begin() const { return vector_.begin(); }
  const_iterator end() const { return vector_.end(); }
  const_iterator cbegin() const { return vector_.cbegin(); }
  const_iterator cend() const { return vector_.cend(); }

  template <typename K>
  iterator lower_bound(const K& key) {
    return std::lower_bound(begin(), end(), key,
                            [this](const Entry& entry, const K& k) {
                              return comp_(entry.first, k);
                            });
  }

  template <typename K>
  const_iterator lower_bound(const K& key) const {
    return std::lower_bound(begin(), end(), key,
                            [this](const Entry& entry, const K& k) {
                              return comp_(entry.first, k);
                            });
  }

  template <typename K>
  iterator upper_bound(const K& key) {
    return std::upper_bound(begin(), end(), key,
                            [this](const K& k, const Entry& entry) {
                              return comp_(k, entry.first);
                            });
  }

  template <typename K>
  const_iterator upper_bound(const K& key) const {
    return std::upper_bound(begin(), end(), key,
                            [this](const K& k, const Entry& entry) {
                              return comp_(k, entry.first);
                            });
  }

  template <typename K>
  iterator find(const K& key) {
    iterator it = lower_bound(key);
    if (it != end() && !comp_(key, it->first)) {
      return it;
    }
    return end();
  }

  template <typename K>
  const_iterator find(const K& key) const {
    const_iterator it = lower_bound(key);
    if (it != end() && !comp_(key, it->first)) {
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

  std::pair<iterator, bool> insert(const Entry& entry) {
    iterator it = lower_bound(entry.first);
    if (it != end() && !comp_(entry.first, it->first)) {
      return {it, false};
    }
    const size_t index = UNSAFE_BUFFERS(it - begin());
    vector_.insert(index, entry);
    return {UNSAFE_BUFFERS(begin() + index), true};
  }

  std::pair<iterator, bool> insert(Entry&& entry) {
    iterator it = lower_bound(entry.first);
    if (it != end() && !comp_(entry.first, it->first)) {
      return {it, false};
    }
    const size_t index = UNSAFE_BUFFERS(it - begin());
    vector_.insert(index, std::move(entry));
    return {UNSAFE_BUFFERS(begin() + index), true};
  }

  template <typename K, typename V>
  std::pair<iterator, bool> insert_or_assign(K&& key, V&& val) {
    iterator it = lower_bound(key);
    if (it != end() && !comp_(key, it->first)) {
      it->second = std::forward<V>(val);
      return {it, false};
    }
    const size_t index = UNSAFE_BUFFERS(it - begin());
    vector_.insert(index, Entry(std::forward<K>(key), std::forward<V>(val)));
    return {UNSAFE_BUFFERS(begin() + index), true};
  }

  template <typename K>
  ValueType& operator[](K&& key) {
    iterator it = lower_bound(key);
    if (it != end() && !comp_(key, it->first)) {
      return it->second;
    }
    const size_t index = UNSAFE_BUFFERS(it - begin());
    ValueType default_val{};
    if (vector_.GetAllocationHandle()) {
      internal::PropagateAllocationHandle(default_val,
                                          *vector_.GetAllocationHandle());
    }
    vector_.insert(index, Entry(std::forward<K>(key), std::move(default_val)));
    return vector_[index].second;
  }

  template <typename U = Key>
    requires(!std::is_same_v<U, KeyType> && std::is_convertible_v<U*, KeyType>)
  ValueType& operator[](U* ptr) {
    return (*this)[KeyType(ptr)];
  }

  iterator erase(iterator it) {
    CHECK(it >= begin() && it < end());
    const size_t index = UNSAFE_BUFFERS(it - begin());
    vector_.erase(index);
    return UNSAFE_BUFFERS(begin() + index);
  }

  iterator erase(const_iterator it) {
    CHECK(it >= begin() && it < end());
    const size_t index = UNSAFE_BUFFERS(it - begin());
    vector_.erase(index);
    return UNSAFE_BUFFERS(begin() + index);
  }

  template <typename K>
    requires(!std::is_same_v<std::decay_t<K>, iterator> &&
             !std::is_same_v<std::decay_t<K>, const_iterator>)
  size_t erase(const K& key) {
    iterator it = find(key);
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

using fxgc::StackMap;

#endif  // FXJS_GC_STACK_MAP_H_
