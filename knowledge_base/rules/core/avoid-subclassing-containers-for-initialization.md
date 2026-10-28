---
name: pdfium/core/avoid-subclassing-containers-for-initialization
description: When designing container or buffer types with different initialization policies, use static factory methods or template parameters rather than subclassing
rubric: design
severity: should_fix
---

**Rule.** Do not create distinct subclasses of a container or buffer type merely
to distinguish initialization policies (such as zero-initialized versus
uninitialized memory). Instead, provide explicit static factory methods (such as
Uninit() and Zeroed()) on a unified container type or parameterize via template
arguments with converting move operations so instances can be move-constructed
and cross-assigned without casts or slicing risks.

**Why.** Container variants that share identical internal layout and memory
management semantics should be interchangeable under move operations.
Subclassing prevents move construction and assignment across initialization
policies without explicit casts, whereas static factory methods or converting
move operators on a unified container preserve seamless ownership transfer.

## Examples

Bad:

```cpp
template <typename T>
class FixedSizeDataVector { ... };

// Anti-pattern: Subclassing solely to select initialization policy
template <typename T>
class FixedZeroedDataVector : public FixedSizeDataVector<T> { ... };

template <typename T>
class FixedUninitDataVector : public FixedSizeDataVector<T> { ... };
```

Good:

```cpp
template <typename T>
class FixedSizeDataVector {
 public:
  static FixedSizeDataVector Uninit(size_t size);
  static FixedSizeDataVector Zeroed(size_t size);

  FixedSizeDataVector(FixedSizeDataVector&&) noexcept = default;
  FixedSizeDataVector& operator=(FixedSizeDataVector&&) noexcept = default;
};
```
