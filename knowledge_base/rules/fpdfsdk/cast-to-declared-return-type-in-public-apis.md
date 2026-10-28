---
name: pdfium/fpdfsdk/cast-to-declared-return-type-in-public-apis
description: When casting return values in public FPDF_* APIs declared with unsigned long, cast directly to unsigned long instead of fixed-width uint32_t
rubric: correctness
severity: should_fix
---

**Rule.** In public API implementations (`fpdfsdk/`), do not use fixed-width
integer types such as `uint32_t` when casting return values for functions
declared to return `unsigned long` or other fundamental C integer types. Cast
directly to the function's declared return type (such as `static_cast<unsigned
long>(...)`).

**Why.** Fundamental C types like `unsigned long` vary in width across platforms
(64 bits on LP64 platforms such as 64-bit Linux and macOS, but 32 bits on LLP64
Windows and 32-bit platforms), whereas `uint32_t` is fixed at 32 bits. Casting
to `uint32_t` creates a type mismatch, prematurely truncates container sizes on
64-bit architectures, and relies on architecture-specific type width
assumptions.

## Examples

Bad:

```cpp
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDF_GetOCGCount(FPDF_DOCUMENT document) {
  // ...
  return static_cast<uint32_t>(oc_context->GetOCGNames().size());
}
```

Good:

```cpp
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDF_GetOCGCount(FPDF_DOCUMENT document) {
  // ...
  return static_cast<unsigned long>(oc_context->GetOCGNames().size());
}
```
