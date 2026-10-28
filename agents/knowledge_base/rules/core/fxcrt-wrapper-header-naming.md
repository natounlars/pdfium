---
name: pdfium/core/fxcrt-wrapper-header-naming
description: When adding standard library or allocator wrapper headers in core/fxcrt, use the fx_<type>_wrappers.h naming convention rather than generic *_util.h names
rubric: readability
severity: nit
---

**Rule.** Name header files defining standard library adapters, PartitionAlloc
wrappers, or custom allocator bindings in `core/fxcrt` using the
`fx_<type>_wrappers.h` naming convention (such as `fx_string_wrappers.h`,
`fx_memory_wrappers.h`, `fx_memcpy_wrappers.h`). Avoid generic `stl_*_util.h` or
`*_util.h` filenames.

**Why.** Consistent `fx_<type>_wrappers.h` filenames clarify that the header
provides subsystem-specific wrappers and memory adapters for standard library
types rather than arbitrary utility functions, matching existing conventions
across `core/fxcrt`.

## Examples

Bad:

```cpp
// In core/fxcrt/stl_string_util.h
#ifndef CORE_FXCRT_STL_STRING_UTIL_H_
#define CORE_FXCRT_STL_STRING_UTIL_H_

#include <string>
#include "core/fxcrt/fx_memory_wrappers.h"

namespace fxcrt {
using string = std::basic_string<char, std::char_traits<char>, FxStringAllocator<char>>;
}  // namespace fxcrt

#endif  // CORE_FXCRT_STL_STRING_UTIL_H_
```

Good:

```cpp
// In core/fxcrt/fx_string_wrappers.h
#ifndef CORE_FXCRT_FX_STRING_WRAPPERS_H_
#define CORE_FXCRT_FX_STRING_WRAPPERS_H_

#include <string>
#include "core/fxcrt/fx_memory_wrappers.h"

namespace fxcrt {
using string = std::basic_string<char, std::char_traits<char>, FxStringAllocator<char>>;
}  // namespace fxcrt

#endif  // CORE_FXCRT_FX_STRING_WRAPPERS_H_
```
