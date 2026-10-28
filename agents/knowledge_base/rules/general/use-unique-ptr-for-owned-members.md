---
name: pdfium/use-unique-ptr-for-owned-members
description: When declaring class or struct data members that own dynamically allocated objects, use std::unique_ptr<T> instead of owning raw pointers T*
rubric: safety
severity: should_fix
---

**Rule.** Store heap-allocated member objects that a class or struct owns in
std::unique_ptr<T> rather than raw pointers (T*), especially when populating
them from factory functions or allocations that transfer ownership to the
caller. Avoid manual pointer bookkeeping and manual delete in destructors for
owned single-owner resources.

**Why.** Raw pointers do not automatically manage resource lifetime or invoke
destructors, risking memory leaks when destructors are omitted or cleanup paths
are missed. Using std::unique_ptr<T> makes exclusive ownership explicit and
guarantees automatic cleanup when the enclosing object is destroyed or reset.

## Examples

Bad:

```cpp
class AllocatorWrapper {
 public:
  ~AllocatorWrapper() { delete wrapped_; }

 private:
  v8::ArrayBuffer::Allocator* wrapped_ = nullptr;
};
```

Good:

```cpp
class AllocatorWrapper {
 public:
  AllocatorWrapper() = default;
  ~AllocatorWrapper() = default;

 private:
  std::unique_ptr<v8::ArrayBuffer::Allocator> wrapped_;
};
```
