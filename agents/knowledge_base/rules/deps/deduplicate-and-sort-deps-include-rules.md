---
name: pdfium/deps/deduplicate-and-sort-deps-include-rules
description: When modifying DEPS files, keep include_rules and specific_include_rules sorted alphabetically and remove redundant narrower entries subsumed by broader directory rules
rubric: readability
severity: should_fix
---

**Rule.** Keep entries in DEPS files (including include_rules and
specific_include_rules lists or dictionaries) sorted alphabetically. When adding
or modifying include rules, remove narrower file-level or subfolder entries that
are subsumed by broader directory rules (e.g., remove `+path/to/dir/file.h` when
`+path/to/dir` is already present).

**Why.** Directory-level rules in DEPS automatically permit includes for all
files and subdirectories within that path, making narrower specific entries
redundant. Maintaining deduplicated, alphabetically sorted include rules ensures
consistency across the codebase, simplifies dependency scanning, and prevents
unnecessary merge conflicts.

## Examples

Bad:

```cpp
# In DEPS
include_rules = [
  '+third_party/skia/include',
  '+third_party/rust/cxx/v1/cxx.h',
  '+third_party/rust/cxx',
]
```

Good:

```cpp
# In DEPS
include_rules = [
  '+third_party/rust/cxx',
  '+third_party/skia/include',
]
```
