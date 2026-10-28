---
name: pdfium/wrap-iterator-arithmetic-in-unsafe-todo
description: When performing unchecked container iterator arithmetic such as begin() + index, wrap the expression in UNSAFE_TODO rather than std::next
rubric: safety
severity: should_fix
---

**Rule.** When stepping container iterators by an index or offset (such as
`container.begin() + index` or `container.end() - offset`) where direct
container indexing or safe span methods cannot be used, wrap the iterator
arithmetic in `UNSAFE_TODO(...)` (or `UNSAFE_BUFFERS(...)`). Do not replace
unchecked iterator arithmetic with `std::next()` or `std::prev()`, as standard
iterator advancement helpers provide no bounds checks or buffer safety.

**Why.** Iterator arithmetic performs unchecked offset stepping across container
elements. Wrapping such operations in `UNSAFE_TODO(...)` explicitly documents
unchecked buffer stepping for the compiler's unsafe-buffer analysis, whereas
using `std::next()` or `std::prev()` bypasses unsafe-buffer warnings without
adding runtime bounds safety.

## Examples

Bad:

```cpp
page_object_list_.insert(page_object_list_.begin() + index,
                         std::move(page_obj));
// Disguising iterator arithmetic with std::next:
auto it = std::next(page_object_list_.begin(), index);
page_object_list_.erase(it);
```

Good:

```cpp
page_object_list_.insert(UNSAFE_TODO(page_object_list_.begin() + index),
                         std::move(page_obj));
page_object_list_.erase(UNSAFE_TODO(page_object_list_.begin() + index));
```
