---
name: pdfium/fpdfsdk/avoid-public-api-prefixes-for-internal-helpers
description: When defining internal helper functions in fpdfsdk/, do not use public C API prefixes like FPDF_*; place helpers in anonymous namespaces with PascalCase names
rubric: readability
severity: should_fix
---

**Rule.** In public API implementation files (`fpdfsdk/`), do not give internal
helper functions public C API prefixes (such as `FPDF_` or `FPDF<Entity>_`).
Place file-local helpers in an anonymous namespace (or internal helper headers)
and name them with standard C++ `PascalCase` identifiers (e.g.
`GetParamObject`).

**Why.** Prefixes such as `FPDF_` and `FPDF<Entity>_` are reserved for exported
public C API entry points (`FPDF_EXPORT`). Naming internal helpers with public
prefixes obscures API boundaries, creates confusion about whether a function is
public or private, and risks accidental naming collisions with future public SDK
exports.

## Examples

Bad:

```cpp
// Bad: Internal helper using public C API naming prefix
RetainPtr<const CPDF_Object> FPDFPageObjMark_GetParamObject(
    void* out_value,
    FPDF_PAGEOBJECTMARK mark,
    FPDF_BYTESTRING key) {
  // ...
}
```

Good:

```cpp
// Good: File-local helper in anonymous namespace with standard PascalCase name
namespace {

RetainPtr<const CPDF_Object> GetParamObject(
    void* out_value,
    FPDF_PAGEOBJECTMARK mark,
    FPDF_BYTESTRING key) {
  // ...
}

}  // namespace
```
