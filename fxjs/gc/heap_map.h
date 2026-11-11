// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FXJS_GC_HEAP_MAP_H_
#define FXJS_GC_HEAP_MAP_H_

#include <functional>
#include <utility>

#include "fxjs/gc/heap_tree.h"
#include "v8/include/cppgc/macros.h"
#include "v8/include/cppgc/type-traits.h"
#include "v8/include/cppgc/visitor.h"

namespace fxgc {

// An ordered map whose entries are stored in a balanced Red-Black tree of
// cppgc::GarbageCollected nodes on the GC heap, supporting full write barriers.
template <typename Key, typename Value, typename Compare = std::less<>>
class HeapMap {
  CPPGC_DISALLOW_NEW();

 public:
  static_assert(cppgc::IsGarbageCollectedOrMixinTypeV<Key> ||
                    cppgc::IsGarbageCollectedOrMixinTypeV<Value>,
                "Use std::map instead for non-gc'd key-value pairs");

  using TreeType = HeapTree<Key, Value, Compare>;
  using iterator = typename TreeType::iterator;
  using const_iterator = typename TreeType::const_iterator;
  using KeyType = typename TreeType::KeyType;
  using ValueType = typename TreeType::ValueType;

  HeapMap() = default;
  explicit HeapMap(cppgc::AllocationHandle& handle,
                   const Compare& comp = Compare())
      : tree_(handle, comp) {}

  void SetAllocationHandle(cppgc::AllocationHandle& handle) {
    tree_.SetAllocationHandle(handle);
  }

  void Trace(cppgc::Visitor* visitor) const { visitor->Trace(tree_); }

  size_t size() const { return tree_.size(); }
  bool empty() const { return tree_.empty(); }
  void clear() { tree_.clear(); }

  iterator begin() { return tree_.begin(); }
  iterator end() { return tree_.end(); }
  const_iterator begin() const { return tree_.begin(); }
  const_iterator end() const { return tree_.end(); }

  std::pair<iterator, bool> insert(const KeyType& k, const ValueType& v) {
    return tree_.insert(k, v);
  }

  iterator find(const Key& k) { return tree_.find(k); }
  const_iterator find(const Key& k) const { return tree_.find(k); }
  bool contains(const Key& k) const { return tree_.contains(k); }
  size_t erase(const Key& k) { return tree_.erase(k); }
  iterator erase(const iterator& it) { return tree_.erase(it); }

  ValueType& operator[](const KeyType& k) { return tree_[k]; }

 private:
  TreeType tree_;
};

}  // namespace fxgc

using fxgc::HeapMap;

#endif  // FXJS_GC_HEAP_MAP_H_
