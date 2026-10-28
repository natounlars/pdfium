---
name: pdfium/prefer-nullptr-over-default-constructed-smart-pointer
description: When inserting, appending, or passing null smart pointers such as RetainPtr or std::unique_ptr, use nullptr instead of explicitly default-constructing the type
rubric: readability
severity: nit
---

**Rule.** Prefer `nullptr` over explicitly default-constructing smart pointer
objects (such as `RetainPtr<T>()`, `std::unique_ptr<T>()`, or `ScopedFPDF<T>()`)
when inserting, pushing, assigning, or passing null values into containers or
functions. Smart pointer types implicitly convert from `std::nullptr_t`, making
explicit type construction redundant.

**Why.** Explicitly naming and default-constructing smart pointer types adds
unnecessary boilerplate and reduces readability compared to passing `nullptr`
directly.

## Examples

Bad:

```cpp
// Redundant explicit default-construction of smart pointers
xfa_page_list_.insert(xfa_page_list_.begin() + page_index, num_pages, RetainPtr<CPDFXFA_Page>());
elements_.push_back(std::unique_ptr<Element>());
```

Good:

```cpp
// Pass nullptr directly for implicit conversion to empty smart pointer
xfa_page_list_.insert(xfa_page_list_.begin() + page_index, num_pages, nullptr);
elements_.push_back(nullptr);
```
