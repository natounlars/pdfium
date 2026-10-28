---
name: pdfium/list-source-and-header-files-in-gn-sources
description: When adding, renaming, or removing C++ header or source files, keep BUILD.gn `sources` synchronized by explicitly listing all new files and pruning obsolete paths
rubric: correctness
severity: blocking
---

**Rule.** When adding, moving, or renaming C++ source or header files (`.h`,
`.cc`, `.cpp`), explicitly list them in the `sources` list of the corresponding
`BUILD.gn` or `.gni` target (such as `source_set`, `static_library`, or
`executable`). Conversely, do not leave deleted, renamed, obsolete, or
nonexistent source files in `sources` lists when refactoring or migrating build
targets.

**Why.** In GN build configurations, all active source and header files
belonging to a target must be listed in `sources` for accurate dependency
tracking, `gn check` header validation, IDE project generation, and complete
distribution packaging. Conversely, referencing deleted or nonexistent source
files causes compile failures and leaves stale references that mislead
maintainers.

## Examples

Bad:

```cpp
// Variant 1: Adding a new header core/fxcrt/to_underlying.h without listing it in core/fxcrt/BUILD.gn:
#ifndef CORE_FXCRT_TO_UNDERLYING_H_
#define CORE_FXCRT_TO_UNDERLYING_H_

#include <type_traits>

namespace fxcrt {
template <typename Enum>
constexpr auto to_underlying(Enum e) noexcept {
  return static_cast<std::underlying_type_t<Enum>>(e);
}
}  // namespace fxcrt

#endif  // CORE_FXCRT_TO_UNDERLYING_H_

# Variant 2: Stale individual file left after migrating to upstream source set in BUILD.gn:
sources += skia_ports_fontmgr_android_sources
sources += [ "//third_party/skia/src/ports/SkFontMgr_android_factory.cpp" ]
```

Good:

```cpp
# Variant 1: Explicitly list new header in core/fxcrt/BUILD.gn:
source_set("fxcrt") {
  sources = [
    ...
    "bytestring.h",
    "to_underlying.h",
    ...
  ]
}

# Variant 2: Only include existing sources or active source sets in BUILD.gn:
sources += skia_ports_fontmgr_android_sources
```
