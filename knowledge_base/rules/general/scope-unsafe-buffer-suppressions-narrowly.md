---
name: pdfium/scope-unsafe-buffer-suppressions-narrowly
description: When using unsafe buffer suppression blocks like UNSAFE_HEADERS_BEGIN or UNSAFE_BUFFERS, scope them as narrowly as possible and exclude safe headers
rubric: safety
severity: should_fix
---

**Rule.** When suppressing Clang unsafe buffer diagnostics around `#include`
directives or code blocks (such as with `UNSAFE_HEADERS_BEGIN()` /
`UNSAFE_HEADERS_END()` or `UNSAFE_BUFFERS()`), keep the suppression block scoped
as narrowly as possible. Never enclose safe headers (such as buildflags headers,
type definitions, or headers that do not trigger `-Wunsafe-buffer-usage`) inside
unsafe header suppression blocks.

**Why.** Enclosing safe headers or code inside unsafe buffer suppression blocks
needlessly disables Clang `-Wunsafe-buffer-usage` diagnostics across those
files, potentially masking buffer safety violations and unsafe pointer
arithmetic in code that does not require suppression.

## Examples

Bad:

```cpp
UNSAFE_HEADERS_BEGIN()
#include "partition_alloc/partition_alloc_buildflags.h"
#include "partition_alloc/pointers/raw_ptr.h"
UNSAFE_HEADERS_END()
```

Good:

```cpp
#include "partition_alloc/partition_alloc_buildflags.h"
UNSAFE_HEADERS_BEGIN()
#include "partition_alloc/pointers/raw_ptr.h"
UNSAFE_HEADERS_END()
```
