// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FXJS_GC_HEAP_SET_H_
#define FXJS_GC_HEAP_SET_H_

#include <functional>
#include <utility>

#include "fxjs/gc/heap_tree.h"
#include "v8/include/cppgc/macros.h"
#include "v8/include/cppgc/type-traits.h"
#include "v8/include/cppgc/visitor.h"

namespace fxgc {

// An ordered set whose elements are stored in a balanced Red-Black tree of
// cppgc::GarbageCollected nodes on the GC heap, supporting full write barriers.
template <typename T, typename Compare = std::less<>>
class HeapSet {
  CPPGC_DISALLOW_NEW();

 public:
  static_assert(cppgc::IsGarbageCollectedOrMixinTypeV<T>,
                "Use std::set instead for non-gc'd types");

  using TreeType = HeapTree<T, internal::EmptyValue, Compare>;
  using KeyType = typename TreeType::KeyType;

  class iterator {
    CPPGC_STACK_ALLOCATED();

   public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = const KeyType;
    using difference_type = ptrdiff_t;

    iterator() = default;
    explicit iterator(const typename TreeType::iterator& it) : it_(it) {}

    bool operator==(const iterator& other) const { return it_ == other.it_; }
    bool operator!=(const iterator& other) const { return it_ != other.it_; }

    const KeyType& operator*() const { return it_.key(); }
    const KeyType* operator->() const { return &it_.key(); }

    iterator& operator++() {
      ++it_;
      return *this;
    }

    iterator operator++(int) {
      iterator temp = *this;
      ++(*this);
      return temp;
    }

    typename TreeType::iterator tree_iterator() const { return it_; }

   private:
    typename TreeType::iterator it_;
  };

  using const_iterator = iterator;

  HeapSet() = default;
  explicit HeapSet(cppgc::AllocationHandle& handle,
                   const Compare& comp = Compare())
      : tree_(handle, comp) {}

  void SetAllocationHandle(cppgc::AllocationHandle& handle) {
    tree_.SetAllocationHandle(handle);
  }

  void Trace(cppgc::Visitor* visitor) const { visitor->Trace(tree_); }

  size_t size() const { return tree_.size(); }
  bool empty() const { return tree_.empty(); }
  void clear() { tree_.clear(); }

  iterator begin() { return iterator(tree_.begin()); }
  iterator end() { return iterator(tree_.end()); }
  const_iterator begin() const {
    return const_iterator(typename TreeType::iterator(
        const_cast<typename TreeType::Node*>(tree_.begin().node()), &tree_));
  }
  const_iterator end() const {
    return const_iterator(typename TreeType::iterator(nullptr, &tree_));
  }

  std::pair<iterator, bool> insert(const KeyType& val) {
    auto [it, inserted] = tree_.insert(val, internal::EmptyValue{});
    return {iterator(it), inserted};
  }

  std::pair<iterator, bool> insert(T* val) {
    auto [it, inserted] = tree_.insert(KeyType(val), internal::EmptyValue{});
    return {iterator(it), inserted};
  }

  template <typename K>
  iterator find(const K& val) {
    return iterator(tree_.find(val));
  }

  template <typename K>
  const_iterator find(const K& val) const {
    return const_iterator(typename TreeType::iterator(
        const_cast<typename TreeType::Node*>(tree_.find(val).node()), &tree_));
  }

  template <typename K>
  bool contains(const K& val) const {
    return tree_.contains(val);
  }

  template <typename K>
  size_t erase(const K& val) {
    return tree_.erase(val);
  }

  iterator erase(const iterator& it) {
    return iterator(tree_.erase(it.tree_iterator()));
  }

 private:
  TreeType tree_;
};

}  // namespace fxgc

using fxgc::HeapSet;

#endif  // FXJS_GC_HEAP_SET_H_
