---
name: pdfium/use-snake-case-for-starlark-builder-names
description: When defining or modifying builder names in LUCI Starlark configuration files (*.star), use snake_case with underscores rather than kebab-case with hyphens
rubric: readability
severity: should_fix
---

**Rule.** In LUCI and Starlark CI configuration files (*.star), format builder
and job names in snake_case using underscores rather than kebab-case with
hyphens (e.g., 'metadata_validator' instead of 'metadata-validator').

**Why.** Consistent snake_case naming matches established repository conventions
across builder definitions, recipes, and CI configuration, preventing mixed
naming conventions and keeping builder identifiers predictable.

## Examples

Bad:

```cpp
luci.builder(
    name = "metadata-validator",
    recipe = "metadata_validator",
)
```

Good:

```cpp
luci.builder(
    name = "metadata_validator",
    recipe = "metadata_validator",
)
```
