---
name: pdfium/headers-no-forwarding-wrapper-headers-for-dependencies
description: When including third-party or dependency headers, include them directly at use sites rather than creating forwarding or wrapper headers that merely re-export them
rubric: design
severity: should_fix
---

**Rule.** Do not create forwarding or wrapper header files that merely #include
and re-export third-party or dependency headers. Include third-party and
dependency headers directly at the point of use across the codebase.

**Why.** Forwarding headers introduce unnecessary indirection, make include
graphs harder to trace, and cause path ambiguity between standalone PDFium
builds and embedder repositories (such as Chromium).

## Examples

Bad:

```cpp
// skia/include/rust/cxx.h
#ifndef SKIA_INCLUDE_RUST_CXX_H_
#define SKIA_INCLUDE_RUST_CXX_H_

#include "third_party/rust/cxx/v1/cxx.h"

#endif  // SKIA_INCLUDE_RUST_CXX_H_
```

Good:

```cpp
// core/fxge/skrifa/src/outlines.h
#ifndef CORE_FXGE_SKRIFA_SRC_OUTLINES_H_
#define CORE_FXGE_SKRIFA_SRC_OUTLINES_H_

#include "third_party/rust/cxx/v1/cxx.h"

#endif  // CORE_FXGE_SKRIFA_SRC_OUTLINES_H_
```
