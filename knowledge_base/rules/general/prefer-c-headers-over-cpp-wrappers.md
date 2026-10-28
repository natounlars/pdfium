---
name: pdfium/prefer-c-headers-over-cpp-wrappers
description: When including C standard library facilities, prefer C-style headers (<stdint.h>, <stddef.h>) over C++ <c...> wrappers (<cstdint>, <cstddef>) to supply global namespace types
rubric: readability
severity: should_fix
---

**Rule.** Prefer standard C library headers (such as <stdint.h>, <stddef.h>,
<stdlib.h>, <string.h>, and <inttypes.h>) over their C++ <c...> wrapper
counterparts (such as <cstdint>, <cstddef>, <cstdlib>, <cstring>, and
<cinttypes>). In particular, include <stdint.h> rather than <cstdint> when using
fixed-width integer types (such as uint8_t, uint16_t, uint32_t, uint64_t,
int32_t, int64_t, and uintptr_t) in the global namespace. Avoid redundant
wrapper includes and do not include both the C header and its C++ wrapper in the
same file.

**Why.** PDFium follows Chromium conventions standardizing on unprefixed global
types (such as uint32_t, size_t, and uintptr_t) supplied directly by C-style
headers rather than std::-qualified types from C++ <c...> wrappers. In C++,
<cstdint> defines types in namespace std and does not guarantee placing them in
the global namespace across all toolchains. Standardizing on C headers ensures
consistency across core and third-party-facing interfaces and avoids redundant
wrapper overhead or mixed header styles.

## Examples

Bad:

```cpp
// Bad: Using C++ wrappers and redundant duplicate includes
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdint.h>

std::uint32_t count = 0;
uintptr_t address = reinterpret_cast<uintptr_t>(ptr);
```

Good:

```cpp
// Good: Using C-style standard headers and global namespace types
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <algorithm>

uint32_t count = 0;
uintptr_t address = reinterpret_cast<uintptr_t>(ptr);
```
