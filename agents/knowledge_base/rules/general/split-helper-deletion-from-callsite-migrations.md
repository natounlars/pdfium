---
name: pdfium/split-helper-deletion-from-callsite-migrations
description: When migrating codebase-wide utility helpers or APIs to standard alternatives, split call-site migrations from deleting the helper definition into separate CLs
rubric: change_scope
severity: should_fix
---

**Rule.** When refactoring codebase-wide utility helpers or APIs to standard
library or project alternatives, split the migration of existing call sites from
the final deletion of the helper definition into separate CLs. Migrate and land
all call sites first, and remove the obsolete helper declaration and definition
in a dedicated follow-on single-file CL.

**Why.** Combining mass call-site migrations with helper deletions in a single
large CL complicates code review, creates merge conflicts for concurrently
developed CLs that still reference the helper, and makes cherry-picks or
bisecting regressions harder.

## Examples

Bad:

```cpp
// In a multi-file CL replacing fxcrt::Fill() across call sites:
// core/fxcrt/stl_util.h
- template <typename T, typename V>
- void Fill(T&& container, const V& value) {
-   std::fill(std::begin(container), std::end(container), value);
- }
```

Good:

```cpp
// In the call-site migration CL, retain the helper definition in stl_util.h:
template <typename T, typename V>
void Fill(T&& container, const V& value) {
  std::fill(std::begin(container), std::end(container), value);
}

// In a dedicated follow-on CL after all call sites are landed:
// core/fxcrt/stl_util.h
- template <typename T, typename V>
- void Fill(T&& container, const V& value) { ... }
```
