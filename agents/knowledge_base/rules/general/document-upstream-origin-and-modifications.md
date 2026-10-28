---
name: pdfium/document-upstream-origin-and-modifications
description: When porting, adapting, or refactoring files from Chromium or upstream sources, maintain a top-of-file header comment identifying the upstream origin and listing all local modifications
rubric: readability
severity: should_fix
---

**Rule.** When importing, porting, or adapting files from Chromium or other
upstream sources into PDFium, include a top-of-file header comment identifying
the upstream source file and enumerating all local modifications made for PDFium
(such as namespace changes, include guard adjustments, or substituted types and
dependencies). Additionally, when modifying, re-syncing, or refactoring these
files, keep the modification notes synchronized by adding new deviations and
removing obsolete notes when customizations (such as retained templates or
compatibility helpers) are deleted or realigned with upstream.

**Why.** Documenting the upstream origin and intentional deviations clarifies
why a file differs from upstream, simplifying future syncs, rebases, and bug
fixes. Keeping the modification notes synchronized prevents misleading
developers and reviewers into assuming downstream customizations or workarounds
are still present when they have been removed.

## Examples

Bad:

```cpp
// Variant 1: Ported file without origin comment and modification list.
#ifndef CORE_FXCRT_CONTAINERS_CONTAINS_H_
#define CORE_FXCRT_CONTAINERS_CONTAINS_H_

#include "core/fxcrt/unowned_ptr.h"

namespace pdfium {
// ...
}  // namespace pdfium

// Variant 2: Stale modification notes after removing downstream customization.
// This is Chromium's span.h with the following modifications:
// - Kept EnableIfSpanCompatibleContainer as in prior versions.
// - Added reinterpret_span() helper.

// (EnableIfSpanCompatibleContainer template definition deleted below)
template <typename T, size_t Extent>
class span;
```

Good:

```cpp
// Variant 1: Top-of-file comment documents origin and local modifications.
#ifndef CORE_FXCRT_CONTAINERS_CONTAINS_H_
#define CORE_FXCRT_CONTAINERS_CONTAINS_H_

#include "core/fxcrt/unowned_ptr.h"

// This is Chromium's base/containers/contains.h, adapted to work with PDFium's
// codebase with the following modifications:
// - Updated include guards.
// - Replaced namespace base with namespace pdfium.
// - Switched from raw_ptr to UnownedPtr.

namespace pdfium {
// ...
}  // namespace pdfium

// Variant 2: Updated modification list after removing obsolete deviation.
// This is Chromium's span.h with the following modifications:
// - Added reinterpret_span() helper.

template <typename T, size_t Extent>
class span;
```
