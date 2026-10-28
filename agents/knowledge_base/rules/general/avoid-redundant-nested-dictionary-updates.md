---
name: pdfium/avoid-redundant-nested-dictionary-updates
description: When updating dictionaries or configuration properties in nested conditional blocks, avoid redundantly re-assigning keys already populated in enclosing scopes
rubric: readability
severity: nit
---

**Rule.** When populating dictionaries, configuration properties, or mapping
objects across nested conditional branches, only assign new or modified keys in
inner blocks. Do not redundantly re-assign or re-update keys that were already
established in an outer enclosing scope.

**Why.** Re-specifying keys already set in an outer conditional block introduces
redundant dead code, clutters nested updates, and obscures which properties are
uniquely configured by each nested condition.

## Examples

Bad:

```cpp
if "skia" in name:
    properties.update({"skia": True})
    if name.startswith("win"):
        # Redundant "skia": True was already set in outer block.
        properties.update({"skia": True, "selected_tests_only": True})
```

Good:

```cpp
if "skia" in name:
    properties.update({"skia": True})
    if name.startswith("win"):
        # Only assign properties specific to this nested branch.
        properties.update({"selected_tests_only": True})
```
