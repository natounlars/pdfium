---
name: pdfium/separate-include-groups-with-blank-lines
description: 'In C++ files, organize #include directives into standard categories (primary header, C system, C++, third-party, project, conditional blocks) separated by blank lines and sorted alphabetically'
rubric: readability
severity: should_fix
---

**Rule.** In C++ source and header files, organize `#include` directives into
standard sections: (1) in implementation (.cc/.cpp/.mm) or test files, the
primary associated or tested header (e.g. "core/foo/foo.h" in foo.cc), (2) C
system headers (e.g. <stdint.h>, <stdio.h>), (3) C++ standard library headers
(e.g. <algorithm>, <utility>, <vector>), (4) third-party library headers (e.g.
"third_party/..."), (5) project headers (e.g. "core/...", "fpdfsdk/...",
"fxcrt/..."), and (6) conditional `#include` blocks guarded by preprocessor
macros (e.g. `#if defined(...)`, `#ifdef`, `#if BUILDFLAG(...)`) placed in a
dedicated section at the bottom below all unconditional includes. Separate each
non-empty section with a single blank line, keep headers within each section
contiguous without spurious blank lines, and sort headers alphabetically within
each section (including within conditional blocks).

**Why.** Placing the primary associated header first verifies that it is
self-contained and compiles without hidden prerequisite dependencies. Separating
standard include categories with blank lines and maintaining alphabetical
sorting keeps dependencies clean, minimizes merge conflicts, and ensures
automated formatting tools operate deterministically. Placing conditional and
platform-specific include blocks in a separate section at the bottom prevents
fragmentation of unconditional headers and isolates feature-flagged
dependencies.

## Examples

Bad:

```cpp
// Bad: Primary header misplaced, categories mixed without blank lines, and conditional includes interleaved
#include <algorithm>
#include <stdio.h>
#include "core/fxcodec/brotli/brotli_decoder.h"

#if defined(PDF_ENABLE_BROTLI)
#include "third_party/brotli/include/brotli/decode.h"
#endif

#include "core/fxcrt/check.h"
#include "core/fxcrt/span.h"
```

Good:

```cpp
// Good: Primary header first, categories separated by blank lines, sorted alphabetically, conditional includes at bottom
#include "core/fxcodec/brotli/brotli_decoder.h"

#include <stdio.h>

#include <algorithm>

#include "core/fxcrt/check.h"
#include "core/fxcrt/span.h"

#if defined(PDF_ENABLE_BROTLI)
#include "third_party/brotli/include/brotli/decode.h"
#endif
```
