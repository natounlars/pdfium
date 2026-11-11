// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FXJS_GC_HEAP_TREE_H_
#define FXJS_GC_HEAP_TREE_H_

#include <stddef.h>

#include <functional>
#include <type_traits>
#include <utility>

#include "core/fxcrt/check.h"
#include "core/fxcrt/unowned_ptr.h"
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

struct EmptyValue {
  void Trace(cppgc::Visitor*) const {}
};

template <typename Key, typename Value>
class HeapTreeNode final
    : public cppgc::GarbageCollected<HeapTreeNode<Key, Value>> {
 public:
  using KeyType = MemberIfNeeded<Key>;
  using ValueType = MemberIfNeeded<Value>;

  HeapTreeNode(const KeyType& k, const ValueType& v, HeapTreeNode* p)
      : key(k), value(v), parent(p) {}

  HeapTreeNode(KeyType&& k, ValueType&& v, HeapTreeNode* p)
      : key(std::move(k)), value(std::move(v)), parent(p) {}

  void Trace(cppgc::Visitor* visitor) const {
    visitor->Trace(left);
    visitor->Trace(right);
    visitor->Trace(parent);
    if constexpr (cppgc::IsMemberTypeV<KeyType> ||
                  cppgc::internal::IsTraceableV<KeyType>) {
      visitor->Trace(key);
    }
    if constexpr (cppgc::IsMemberTypeV<ValueType> ||
                  cppgc::internal::IsTraceableV<ValueType>) {
      visitor->Trace(value);
    }
  }

  KeyType key;
  ValueType value;
  cppgc::Member<HeapTreeNode> left;
  cppgc::Member<HeapTreeNode> right;
  cppgc::Member<HeapTreeNode> parent;
  bool is_red = true;
};

}  // namespace internal

// A balanced Red-Black tree where every node is a cppgc::GarbageCollected
// object in the caged heap, ensuring active write barriers and full GC safety.
template <typename Key, typename Value, typename Compare = std::less<>>
class HeapTree {
  CPPGC_DISALLOW_NEW();

 public:
  using Node = internal::HeapTreeNode<Key, Value>;
  using KeyType = typename Node::KeyType;
  using ValueType = typename Node::ValueType;

  class iterator {
    CPPGC_STACK_ALLOCATED();

   public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = std::pair<const KeyType&, ValueType&>;
    using difference_type = ptrdiff_t;

    iterator() = default;
    explicit iterator(Node* node, const HeapTree* tree)
        : node_(node), tree_(tree) {}

    struct Entry {
      const KeyType& key;
      ValueType& value;
    };

    bool operator==(const iterator& other) const { return node_ == other.node_; }
    bool operator!=(const iterator& other) const { return node_ != other.node_; }

    Entry operator*() const { return {node_->key, node_->value}; }
    Node* node() const { return node_; }
    const KeyType& key() const { return node_->key; }
    ValueType& value() const { return node_->value; }

    iterator& operator++() {
      if (node_) {
        node_ = tree_->Successor(node_);
      }
      return *this;
    }

    iterator operator++(int) {
      iterator temp = *this;
      ++(*this);
      return temp;
    }

   private:
    Node* node_ = nullptr;
    const HeapTree* tree_ = nullptr;
  };

  class const_iterator {
    CPPGC_STACK_ALLOCATED();

   public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = std::pair<const KeyType&, const ValueType&>;
    using difference_type = ptrdiff_t;

    const_iterator() = default;
    const_iterator(const iterator& it) : node_(it.node()), tree_(it.tree_) {}
    explicit const_iterator(const Node* node, const HeapTree* tree)
        : node_(node), tree_(tree) {}

    struct ConstEntry {
      const KeyType& key;
      const ValueType& value;
    };

    bool operator==(const const_iterator& other) const {
      return node_ == other.node_;
    }
    bool operator!=(const const_iterator& other) const {
      return node_ != other.node_;
    }

    ConstEntry operator*() const { return {node_->key, node_->value}; }
    const Node* node() const { return node_; }
    const KeyType& key() const { return node_->key; }
    const ValueType& value() const { return node_->value; }

    const_iterator& operator++() {
      if (node_) {
        node_ = tree_->Successor(const_cast<Node*>(node_));
      }
      return *this;
    }

    const_iterator operator++(int) {
      const_iterator temp = *this;
      ++(*this);
      return temp;
    }

   private:
    const Node* node_ = nullptr;
    const HeapTree* tree_ = nullptr;
  };

  HeapTree() = default;
  explicit HeapTree(cppgc::AllocationHandle& handle, const Compare& comp = Compare())
      : handle_(&handle), comp_(comp) {}

  HeapTree(const HeapTree& other) : handle_(other.handle_), comp_(other.comp_) {
    for (const auto& it : other) {
      insert(it.key, it.value);
    }
  }

  HeapTree(HeapTree&& other) noexcept
      : handle_(other.handle_),
        comp_(std::move(other.comp_)),
        root_(other.root_),
        size_(other.size_) {
    other.root_ = nullptr;
    other.size_ = 0;
  }

  HeapTree& operator=(const HeapTree& other) {
    if (this != &other) {
      clear();
      handle_ = other.handle_;
      comp_ = other.comp_;
      for (const auto& it : other) {
        insert(it.key, it.value);
      }
    }
    return *this;
  }

  HeapTree& operator=(HeapTree&& other) noexcept {
    if (this != &other) {
      clear();
      handle_ = other.handle_;
      comp_ = std::move(other.comp_);
      root_ = other.root_;
      size_ = other.size_;
      other.root_ = nullptr;
      other.size_ = 0;
    }
    return *this;
  }

  ~HeapTree() = default;

  void SetAllocationHandle(cppgc::AllocationHandle& handle) {
    handle_ = &handle;
  }

  void Trace(cppgc::Visitor* visitor) const { visitor->Trace(root_); }

  size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }

  void clear() {
    root_ = nullptr;
    size_ = 0;
  }

  iterator begin() { return iterator(Minimum(root_.Get()), this); }
  iterator end() { return iterator(nullptr, this); }
  const_iterator begin() const { return const_iterator(Minimum(root_.Get()), this); }
  const_iterator end() const { return const_iterator(nullptr, this); }

  std::pair<iterator, bool> insert(const KeyType& k, const ValueType& v) {
    CHECK(handle_);
    if (!root_) {
      root_ = cppgc::MakeGarbageCollected<Node>(*handle_, k, v, nullptr);
      root_->is_red = false;
      ++size_;
      return {iterator(root_.Get(), this), true};
    }
    Node* current = root_.Get();
    Node* parent = nullptr;
    bool go_left = false;
    while (current) {
      parent = current;
      if (comp_(k, current->key)) {
        current = current->left.Get();
        go_left = true;
      } else if (comp_(current->key, k)) {
        current = current->right.Get();
        go_left = false;
      } else {
        return {iterator(current, this), false};
      }
    }
    Node* new_node = cppgc::MakeGarbageCollected<Node>(*handle_, k, v, parent);
    if (go_left) {
      parent->left = new_node;
    } else {
      parent->right = new_node;
    }
    InsertFixup(new_node);
    ++size_;
    return {iterator(new_node, this), true};
  }

  template <typename K>
  iterator find(const K& k) {
    return iterator(FindNode(k), this);
  }

  template <typename K>
  const_iterator find(const K& k) const {
    return const_iterator(FindNode(k), this);
  }

  template <typename K>
  bool contains(const K& k) const {
    return FindNode(k) != nullptr;
  }

  template <typename K>
  size_t erase(const K& k) {
    Node* z = FindNode(k);
    if (!z) {
      return 0;
    }
    EraseNode(z);
    return 1;
  }

  iterator erase(const iterator& it) {
    Node* z = it.node();
    if (!z) {
      return end();
    }
    Node* next = Successor(z);
    EraseNode(z);
    return iterator(next, this);
  }

  ValueType& operator[](const KeyType& k) {
    auto [it, inserted] = insert(k, ValueType());
    return it.value();
  }

 private:
  template <typename K>
  Node* FindNode(const K& k) const {
    Node* current = root_.Get();
    while (current) {
      if (comp_(k, current->key)) {
        current = current->left.Get();
      } else if (comp_(current->key, k)) {
        current = current->right.Get();
      } else {
        return current;
      }
    }
    return nullptr;
  }

  Node* Minimum(Node* x) const {
    while (x && x->left) {
      x = x->left.Get();
    }
    return x;
  }

  Node* Maximum(Node* x) const {
    while (x && x->right) {
      x = x->right.Get();
    }
    return x;
  }

  Node* Successor(Node* x) const {
    if (x->right) {
      return Minimum(x->right.Get());
    }
    Node* p = x->parent.Get();
    while (p && x == p->right.Get()) {
      x = p;
      p = p->parent.Get();
    }
    return p;
  }

  void RotateLeft(Node* x) {
    Node* y = x->right.Get();
    x->right = y->left.Get();
    if (y->left) {
      y->left->parent = x;
    }
    y->parent = x->parent.Get();
    if (!x->parent) {
      root_ = y;
    } else if (x == x->parent->left.Get()) {
      x->parent->left = y;
    } else {
      x->parent->right = y;
    }
    y->left = x;
    x->parent = y;
  }

  void RotateRight(Node* y) {
    Node* x = y->left.Get();
    y->left = x->right.Get();
    if (x->right) {
      x->right->parent = y;
    }
    x->parent = y->parent.Get();
    if (!y->parent) {
      root_ = x;
    } else if (y == y->parent->right.Get()) {
      y->parent->right = x;
    } else {
      y->parent->left = x;
    }
    x->right = y;
    y->parent = x;
  }

  void InsertFixup(Node* z) {
    while (z->parent && z->parent->is_red) {
      Node* grand = z->parent->parent.Get();
      if (!grand) {
        break;
      }
      if (z->parent.Get() == grand->left.Get()) {
        Node* y = grand->right.Get();
        if (y && y->is_red) {
          z->parent->is_red = false;
          y->is_red = false;
          grand->is_red = true;
          z = grand;
        } else {
          if (z == z->parent->right.Get()) {
            z = z->parent.Get();
            RotateLeft(z);
          }
          z->parent->is_red = false;
          grand = z->parent->parent.Get();
          if (grand) {
            grand->is_red = true;
            RotateRight(grand);
          }
        }
      } else {
        Node* y = grand->left.Get();
        if (y && y->is_red) {
          z->parent->is_red = false;
          y->is_red = false;
          grand->is_red = true;
          z = grand;
        } else {
          if (z == z->parent->left.Get()) {
            z = z->parent.Get();
            RotateRight(z);
          }
          z->parent->is_red = false;
          grand = z->parent->parent.Get();
          if (grand) {
            grand->is_red = true;
            RotateLeft(grand);
          }
        }
      }
    }
    if (root_) {
      root_->is_red = false;
    }
  }

  void Transplant(Node* u, Node* v) {
    if (!u->parent) {
      root_ = v;
    } else if (u == u->parent->left.Get()) {
      u->parent->left = v;
    } else {
      u->parent->right = v;
    }
    if (v) {
      v->parent = u->parent.Get();
    }
  }

  void EraseNode(Node* z) {
    Node* y = z;
    Node* x = nullptr;
    Node* x_parent = nullptr;
    bool y_original_red = y->is_red;
    if (!z->left) {
      x = z->right.Get();
      x_parent = z->parent.Get();
      Transplant(z, z->right.Get());
    } else if (!z->right) {
      x = z->left.Get();
      x_parent = z->parent.Get();
      Transplant(z, z->left.Get());
    } else {
      y = Minimum(z->right.Get());
      y_original_red = y->is_red;
      x = y->right.Get();
      if (y->parent.Get() == z) {
        x_parent = y;
      } else {
        x_parent = y->parent.Get();
        Transplant(y, y->right.Get());
        y->right = z->right.Get();
        if (y->right) {
          y->right->parent = y;
        }
      }
      Transplant(z, y);
      y->left = z->left.Get();
      if (y->left) {
        y->left->parent = y;
      }
      y->is_red = z->is_red;
    }
    if (!y_original_red) {
      DeleteFixup(x, x_parent);
    }
    --size_;
  }

  void DeleteFixup(Node* x, Node* x_parent) {
    while (x != root_.Get() && (!x || !x->is_red)) {
      if (x == (x_parent ? x_parent->left.Get() : nullptr)) {
        Node* w = x_parent ? x_parent->right.Get() : nullptr;
        if (w && w->is_red) {
          w->is_red = false;
          x_parent->is_red = true;
          RotateLeft(x_parent);
          w = x_parent->right.Get();
        }
        if ((!w || !w->left || !w->left->is_red) &&
            (!w || !w->right || !w->right->is_red)) {
          if (w) {
            w->is_red = true;
          }
          x = x_parent;
          x_parent = x ? x->parent.Get() : nullptr;
        } else {
          if (!w->right || !w->right->is_red) {
            if (w->left) {
              w->left->is_red = false;
            }
            w->is_red = true;
            RotateRight(w);
            w = x_parent->right.Get();
          }
          w->is_red = x_parent->is_red;
          x_parent->is_red = false;
          if (w->right) {
            w->right->is_red = false;
          }
          RotateLeft(x_parent);
          x = root_.Get();
          break;
        }
      } else {
        Node* w = x_parent ? x_parent->left.Get() : nullptr;
        if (w && w->is_red) {
          w->is_red = false;
          x_parent->is_red = true;
          RotateRight(x_parent);
          w = x_parent->left.Get();
        }
        if ((!w || !w->right || !w->right->is_red) &&
            (!w || !w->left || !w->left->is_red)) {
          if (w) {
            w->is_red = true;
          }
          x = x_parent;
          x_parent = x ? x->parent.Get() : nullptr;
        } else {
          if (!w->left || !w->left->is_red) {
            if (w->right) {
              w->right->is_red = false;
            }
            w->is_red = true;
            RotateLeft(w);
            w = x_parent->left.Get();
          }
          w->is_red = x_parent->is_red;
          x_parent->is_red = false;
          if (w->left) {
            w->left->is_red = false;
          }
          RotateRight(x_parent);
          x = root_.Get();
          break;
        }
      }
    }
    if (x) {
      x->is_red = false;
    }
  }

  UnownedPtr<cppgc::AllocationHandle> handle_;
  Compare comp_;
  cppgc::Member<Node> root_;
  size_t size_ = 0;
};

}  // namespace fxgc

#endif  // FXJS_GC_HEAP_TREE_H_
