---
name: pdfium/fpdfsdk/preserve-public-api-backward-compatibility
description: When validating parameters in stable public C APIs (FPDF_*), do not add restrictive checks that break benign caller usage; preserve backward compatibility and document quirks.
rubric: correctness
severity: blocking
---

**Rule.** Do not add restrictive parameter validation checks to stable public C
APIs (FPDF_*) that reject long-standing, benign caller argument combinations and
break backward compatibility for external embedders. Unless an argument
combination causes undefined behavior or memory corruption, preserve existing
behavior, delegate validation to underlying layers, add test coverage for the
edge case, and document recommended usage in header comments.

**Why.** PDFium's public C APIs have strict stability guarantees because they
are consumed by numerous external embedders (such as LibreOffice and Android).
Adding new validation that rejects historically tolerated argument patterns
breaks existing embedder applications without notice.

## Examples

Bad:

```cpp
// In FPDFBitmap_CreateEx():
const bool has_external_memory = !!first_scan;
const bool has_stride = stride != 0;
// Rejects first_scan == nullptr with a non-zero stride, breaking existing callers.
if (has_external_memory != has_stride) {
  return nullptr;
}
```

Good:

```cpp
// Preserve backward compatibility for first_scan == nullptr with a custom stride.
// Delegate validation to the underlying bitmap creation and add regression tests.
if (!pBitmap->Create(width, height, fx_format, pChecker, stride)) {
  return nullptr;
}
```
