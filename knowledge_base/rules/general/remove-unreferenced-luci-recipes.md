---
name: pdfium/remove-unreferenced-luci-recipes
description: When deleting or migrating builders in LUCI Starlark configuration files (*.star), remove any corresponding luci.recipe() declarations no longer referenced by remaining builders
rubric: correctness
severity: should_fix
---

**Rule.** When removing or retiring builders or bots from LUCI Starlark CI
configuration files (*.star), remove any corresponding luci.recipe() definitions
that are no longer referenced by any remaining builders. Verify that no other
builder across CI or try configurations uses the recipe before deleting it.

**Why.** Leaving orphaned recipe declarations after deleting the associated
builders introduces dead configuration and clutter in Starlark files, and causes
obsolete recipe bundle CIPD dependencies to be tracked indefinitely.

## Examples

Bad:

```cpp
# Builder pdfium_gcs_dep_autoroller was removed, but recipe definition remains:
luci.recipe(
    name = "gcs_dep_autoroller",
    cipd_package = "infra/recipe_bundles/chromium.googlesource.com/infra/infra",
    use_bbagent = True,
    use_python3 = True,
)
```

Good:

```cpp
# When removing the pdfium_gcs_dep_autoroller builder, also delete the unreferenced recipe:
# (luci.recipe definition for gcs_dep_autoroller removed alongside builder)
```
