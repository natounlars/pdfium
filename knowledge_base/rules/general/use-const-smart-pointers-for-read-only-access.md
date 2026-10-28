---
name: pdfium/use-const-smart-pointers-for-read-only-access
description: When declaring smart pointers or reference-counted handles where pointees are not modified, specify const element types such as RetainPtr<const T>
rubric: readability
severity: should_fix
---

**Rule.** When holding, returning, or passing smart pointers or handles (such as
`RetainPtr<T>`, `UnownedPtr<T>`, or `std::unique_ptr<T>`) where the referenced
object is only read and not mutated, declare them over `const` element types
(e.g., `RetainPtr<const T>`). Do not use non-const pointee types when read-only
access suffices.

**Why.** Declaring smart pointers to `const` types enforces const-correctness at
compile time, prevents accidental state mutation through the handle, and clearly
communicates to readers and API callers that the referenced object will not be
modified.

## Examples

Bad:

```cpp
// Non-const smart pointer used when only read-only access is needed.
RetainPtr<CPDF_Object> pFieldTypeObj =
    CPDF_FormField::GetMutableFieldAttr(pAnnotDict, pdfium::form_fields::kFT);
ByteString field_type = pFieldTypeObj->GetString();
```

Good:

```cpp
// Const pointee type enforces read-only access and const-correctness.
RetainPtr<const CPDF_Object> pFieldTypeObj =
    CPDF_FormField::GetMutableFieldAttr(pAnnotDict, pdfium::form_fields::kFT);
ByteString field_type = pFieldTypeObj->GetString();
```
