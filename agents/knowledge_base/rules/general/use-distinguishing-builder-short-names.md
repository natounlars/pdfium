---
name: pdfium/use-distinguishing-builder-short-names
description: When configuring builder console entries in Starlark files (*.star), assign a distinct short_name reflecting each builder's specific configuration within its category
rubric: readability
severity: should_fix
---

**Rule.** In Starlark CI and LUCI console view builder definitions (*.star, such
as add_entries_for_builder or luci.console_view_entry), set each builder's
short_name to accurately reflect its distinguishing configuration (such as
cxx23, asan, msan, or rdb) within its category. Do not copy or reuse an existing
or generic short_name from sibling builders in the same category.

**Why.** The short_name parameter forms the column header on LUCI console
dashboards (Milo) within each category. Reusing an existing or generic short
name produces duplicate or ambiguous column headers that make it difficult to
identify failing builder configurations.

## Examples

Bad:

```cpp
add_entries_for_builder(
    name = "linux_xfa_skia_cxx23",
    category = "skia|linux",
    short_name = "xfa",
    swarm_tests = True,
)
```

Good:

```cpp
add_entries_for_builder(
    name = "linux_xfa_skia_cxx23",
    category = "skia|linux",
    short_name = "cxx23",
    swarm_tests = True,
)
```
