---
name: pdfium/omit-compilation-properties-on-non-compiling-builders
description: When configuring non-compiling builders in Starlark files (*.star), omit distributed compilation properties like $build/goma or $build/reclient and remove obsolete configuration dictionaries
rubric: readability
severity: should_fix
---

**Rule.** In Starlark CI and LUCI builder definitions (*.star), do not configure
distributed compilation or compiler cache properties (such as '$build/goma' or
'$build/reclient') on non-compiling builders (such as presubmit, analysis, or
linting bots). Remove obsolete compilation properties and helper dictionaries
when updating or migrating builder definitions.

**Why.** Presubmit, static analysis, and lint builders execute scripts and
recipes that do not compile source code. Configuring remote compilation services
on non-compiling builders creates dead, misleading configuration and risks
unintended toolchain dependencies.

## Examples

Bad:

```cpp
luci.builder(
    name = "pdfium_analysis",
    bucket = "try",
    executable = "pdfium_analysis",
    properties = {
        "builder_group": "tryserver.client.pdfium",
        "$build/goma": _GOMA_ATS_ENABLED,
    },
)
```

Good:

```cpp
luci.builder(
    name = "pdfium_analysis",
    bucket = "try",
    executable = "pdfium_analysis",
    properties = {
        "builder_group": "tryserver.client.pdfium",
    },
)
```
