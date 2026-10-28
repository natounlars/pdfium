---
name: pdfium/use-pdfium-wrap-retain-to-create-retain-ptr
description: When converting an existing raw pointer to a RetainPtr, use pdfium::WrapRetain(raw_ptr) instead of invoking RetainPtr constructors directly or relying on CTAD
rubric: readability
severity: should_fix
---

**Rule.** When creating a RetainPtr from an existing raw pointer, call
pdfium::WrapRetain(raw_ptr) instead of invoking the RetainPtr constructor
directly (e.g., RetainPtr(raw_ptr) or RetainPtr<T>(raw_ptr)) or relying on Class
Template Argument Deduction (CTAD).

**Why.** pdfium::WrapRetain() is PDFium's standard helper idiom (analogous to
Chromium's base::WrapRefCounted()) for creating a RetainPtr from an existing
ref-counted raw pointer. Using the helper function automatically deduces the
template argument and ensures consistent pointer wrapping across the codebase.

## Examples

Bad:

```cpp
// Direct constructor call or CTAD
marks->AddExistingMark(RetainPtr(mark_item));
RetainPtr<CPDF_Dictionary> dict = RetainPtr<CPDF_Dictionary>(raw_dict);
```

Good:

```cpp
// Using pdfium::WrapRetain helper
marks->AddExistingMark(pdfium::WrapRetain(mark_item));
RetainPtr<CPDF_Dictionary> dict = pdfium::WrapRetain(raw_dict);
```
