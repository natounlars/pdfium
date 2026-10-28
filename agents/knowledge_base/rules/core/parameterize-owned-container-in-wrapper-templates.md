---
name: pdfium/core/parameterize-owned-container-in-wrapper-templates
description: When designing container or buffer wrapper class templates, parameterize the owned storage type with a default template argument instead of hardcoding a specific container type
rubric: readability
severity: should_fix
---

**Rule.** When designing container, buffer, or ownership wrapper utility
templates (such as `MaybeOwnedDataVector`), parameterize the owned container or
storage type as a template parameter with a sensible default (e.g., `template
<typename T, typename OwnedType = DataVector<T>>`). Avoid hardcoding the owned
backing container as a fixed internal type alias.

**Why.** Providing the backing container as a defaulted template parameter
allows wrapper templates to be reused with compatible alternative container
types (such as `FixedSizeDataVector` or custom allocators) without requiring
duplicate wrapper implementations or breaking callers who rely on the default
container.

## Examples

Bad:

```cpp
// Bad: hardcodes DataVector<T> as the only backing container.
template <typename T>
class MaybeOwnedDataVector {
 public:
  using OwnedType = DataVector<T>;
  using UnownedType = pdfium::span<T>;

  explicit MaybeOwnedDataVector(OwnedType data)
      : data_(std::move(data)), span_(data_) {}
  explicit MaybeOwnedDataVector(UnownedType span) : span_(span) {}

 private:
  OwnedType data_;
  pdfium::span<T> span_;
};
```

Good:

```cpp
// Good: parameterizes OwnedType with a default so other container types can be used.
template <typename T, typename OwnedType = DataVector<T>>
class MaybeOwnedDataVector {
 public:
  using UnownedType = pdfium::span<T>;

  explicit MaybeOwnedDataVector(OwnedType data)
      : data_(std::move(data)), span_(data_) {}
  explicit MaybeOwnedDataVector(UnownedType span) : span_(span) {}

 private:
  OwnedType data_;
  pdfium::span<T> span_;
};
```
