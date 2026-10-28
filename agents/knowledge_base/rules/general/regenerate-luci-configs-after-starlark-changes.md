---
name: pdfium/regenerate-luci-configs-after-starlark-changes
description: When modifying LUCI Starlark configuration files (*.star), ensure corresponding generated configuration files are regenerated with lucicfg and committed in the CL
rubric: correctness
severity: should_fix
---

**Rule.** When modifying LUCI Starlark configuration scripts (*.star),
regenerate all compiled configuration files by running lucicfg generate
<file>.star (or executing ./\<file\>.star) and commit the updated output files
alongside the Starlark changes.

**Why.** LUCI infrastructure services consume the compiled configuration files
in generated output directories rather than the Starlark source files directly.
Modifying Starlark definitions without committing the regenerated config files
leaves the deployed CI configuration out of sync with the Starlark source.

## Examples

Bad:

```cpp
# main.star modified without committing generated config files:
_LINUX_FOCAL_DIMENSIONS = {
    "cores": "8",
    "cpu": "x86-64",
    "os": "Ubuntu-24.04",
}
```

Good:

```cpp
# Regenerate and commit compiled configs alongside main.star changes:
lucicfg generate main.star
# or execute ./main.star
git add main.star generated/
```
