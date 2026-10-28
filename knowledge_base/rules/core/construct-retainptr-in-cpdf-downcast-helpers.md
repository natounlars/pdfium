---
name: pdfium/core/construct-retainptr-in-cpdf-downcast-helpers
description: When defining RetainPtr downcasting helper overloads for CPDF_Object subclasses, construct RetainPtr<T>(ToType(obj.Get())) directly instead of calling pdfium::WrapRetain
rubric: readability
severity: should_fix
---

**Rule.** When implementing `RetainPtr<T>` downcasting helper overloads for
`CPDF_Object` subclasses (such as `ToArray`, `ToDictionary`, `ToString`, or
`ToReference`) that wrap a raw-pointer downcasting function, construct the smart
pointer directly via `RetainPtr<T>(ToType(obj.Get()))`. Do not wrap the raw
pointer result with `pdfium::WrapRetain(...)`.

**Why.** In `core/fpdfapi/parser/`, downcasting helpers for CPDF objects
uniformly construct target `RetainPtr<T>` instances directly from the
raw-pointer `ToType(...)` overload. Using `RetainPtr<T>(...)` maintains
idiomatic consistency across all CPDF object types and avoids redundant
`pdfium::WrapRetain` helper calls.

## Examples

Bad:

```cpp
inline RetainPtr<const CPDF_String> ToString(RetainPtr<const CPDF_Object> obj) {
  return pdfium::WrapRetain(ToString(obj.Get()));
}
```

Good:

```cpp
inline RetainPtr<const CPDF_String> ToString(RetainPtr<const CPDF_Object> obj) {
  return RetainPtr<const CPDF_String>(ToString(obj.Get()));
}
```
