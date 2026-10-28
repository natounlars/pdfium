---
name: pdfium/samples/no-internal-dependencies-in-samples
description: When writing or modifying sample code under samples/, do not include internal PDFium headers or FXSYS_* helpers; use public/ headers and standard library functions instead.
rubric: design
severity: should_fix
---

**Rule.** Do not introduce internal PDFium dependencies—such as `core/**`
headers, internal namespaces, or `FXSYS_*` wrappers—into sample embedder code
under `samples/`. Sample code must demonstrate pure consumption of the public
API, relying only on `public/**` headers and standard C/C++ library functions.

**Why.** Code in `samples/` demonstrates how embedders consume the public PDFium
API. Depending on internal implementation headers or internal helper wrappers
breaks layering, violates DEPS boundaries, and provides flawed examples to
embedders who do not have access to PDFium internals.

## Examples

Bad:

```cpp
#include "core/fxcrt/fx_memcpy_wrappers.h"

int ExampleDocGetFilePath(IPDF_JSPLATFORM*, void* file_path, int length) {
  if (file_path && length >= kRequired)
    FXSYS_memcpy(file_path, kPath, kRequired);
  return kRequired;
}
```

Good:

```cpp
#include <string.h>

int ExampleDocGetFilePath(IPDF_JSPLATFORM*, void* file_path, int length) {
  if (file_path && length >= kRequired)
    memcpy(file_path, kPath, kRequired);
  return kRequired;
}
```
