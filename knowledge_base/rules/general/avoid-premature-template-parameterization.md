---
name: pdfium/avoid-premature-template-parameterization
description: When defining class or utility templates, avoid unused template parameters or premature configurability; use concrete member types or internal type aliases instead
rubric: design
severity: should_fix
---

**Rule.** Avoid adding unused template parameters, default template arguments,
or premature configurability to classes when only a single concrete type is
needed and supported. Use a concrete member type or class-scoped type alias
(using Alias = ...;) instead of exposing template parameters that callers never
customize or that class member invariants cannot generically support.

**Why.** Speculative template parameterization increases interface complexity
and compile times, leaks hidden member assumptions (such as requiring
copyability or dynamic resizing), and creates an illusion of generality for
types that cannot actually satisfy the class invariants.

## Examples

Bad:

```cpp
template <typename T, typename OwnedType = DataVector<T>>
class MaybeOwnedDataVector {
 public:
  void PushBack(T item) { owned_.push_back(std::move(item)); }

 private:
  OwnedType owned_;
};
```

Good:

```cpp
template <typename T>
class MaybeOwnedDataVector {
 public:
  using OwnedType = DataVector<T>;

  void PushBack(T item) { owned_.push_back(std::move(item)); }

 private:
  OwnedType owned_;
};
```
