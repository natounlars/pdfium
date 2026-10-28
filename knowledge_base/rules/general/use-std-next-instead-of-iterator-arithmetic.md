---
name: pdfium/use-std-next-instead-of-iterator-arithmetic
description: When offsetting container iterators (such as container.begin() or end()), use std::next or std::prev instead of raw iterator addition or subtraction
rubric: safety
severity: should_fix
---

**Rule.** When offsetting container iterators (such as advancing from begin() or
rewinding from end()), use std::next(iter, offset) or std::prev(iter, offset)
instead of raw iterator arithmetic (such as iter + offset or iter - offset).

**Why.** Direct iterator addition or subtraction on contiguous containers (such
as std::vector) performs raw pointer arithmetic that triggers
-Wunsafe-buffer-usage compiler warnings. Using std::next and std::prev
idiomatically advances or rewinds iterators across all standard iterator
categories without unsafe pointer arithmetic.

## Examples

Bad:

```cpp
// Raw iterator addition triggers unsafe buffer warnings.
xfa_page_list_.erase(xfa_page_list_.begin() + page_index);
xfa_page_list_.insert(xfa_page_list_.begin() + page_index, new_page);
```

Good:

```cpp
// Use std::next to advance container iterators safely.
xfa_page_list_.erase(std::next(xfa_page_list_.begin(), page_index));
xfa_page_list_.insert(std::next(xfa_page_list_.begin(), page_index), new_page);
```
