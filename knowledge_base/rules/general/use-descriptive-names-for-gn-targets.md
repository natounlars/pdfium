---
name: pdfium/use-descriptive-names-for-gn-targets
description: When defining GN build targets (such as source_set or static_library), give them descriptive names reflecting their contents rather than generic names like util or helper.
rubric: readability
severity: should_fix
---

**Rule.** Give GN build targets (such as `source_set`, `static_library`, or
`component`) descriptive names that reflect their specific contents, module, or
functionality. Avoid ambiguous generic target names like `util`, `utils`,
`helper`, `helpers`, `common`, or `misc`.

**Why.** Generic target names like `util` or `helper` are ambiguous, make build
dependency graphs harder to understand, and increase the risk of target naming
collisions or confusion when referenced across multiple directories.

## Examples

Bad:

```cpp
source_set("util") {
  sources = [
    "cpdf_contentstream_write_utils.cpp",
    "cpdf_contentstream_write_utils.h",
  ]
  deps = [ "../../fxcrt" ]
}
```

Good:

```cpp
source_set("contentstream_write_utils") {
  sources = [
    "cpdf_contentstream_write_utils.cpp",
    "cpdf_contentstream_write_utils.h",
  ]
  deps = [ "../../fxcrt" ]
}
```
