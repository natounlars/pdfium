---
name: pdfium/core/use-subsystem-wrapper-helpers-for-third-party-c-apis
description: When invoking third-party C library operations encapsulated by subsystem helpers like jpeg_common_*, use the wrapper helpers rather than directly calling C APIs on inner struct members
rubric: readability
severity: should_fix
---

**Rule.** When a subsystem provides wrapper helper functions around third-party
C library operations (such as jpeg_common_* for libjpeg), use the wrapper
helpers consistently at all call sites rather than directly invoking underlying
C library APIs on members of the wrapper struct. Do not bypass subsystem
abstractions by extracting inner C struct pointers (e.g. &jpeg_common.cinfo).

**Why.** Subsystem wrapper helpers encapsulate third-party library error
handling, struct initialization/cleanup, and memory management invariants.
Directly calling underlying C APIs bypasses these invariants and degrades
abstraction uniformity.

## Examples

Bad:

```cpp
// Direct call into libjpeg bypassing the JpegCommon wrapper helper:
jpeg_destroy_decompress(&jpeg_common.cinfo);
```

Good:

```cpp
// Call the subsystem wrapper helper:
jpeg_common_destroy_decompress(&jpeg_common);
```
