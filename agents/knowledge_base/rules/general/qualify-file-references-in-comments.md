---
name: pdfium/qualify-file-references-in-comments
description: When referencing other source, header, or build configuration files in comments, specify the full repository-relative path instead of a bare filename
rubric: readability
severity: nit
---

**Rule.** When referencing other source, header, or build configuration files in
comments across code or GN files, specify the full repository-relative path
(such as `build_overrides/partition_alloc.gni` or `core/fxcrt/fx_string.h`)
rather than a bare filename. Avoid ambiguous basename-only references that
require readers to search or guess which directory contains the file.

**Why.** Referencing the full repository-relative path removes ambiguity across
nested or shadowed directories and enables readers and tooling to immediately
locate the referenced file.

## Examples

Bad:

```cpp
# malloc is controlled by args in partition_alloc.gni.
```

Good:

```cpp
# malloc is controlled by args in build_overrides/partition_alloc.gni.
```
