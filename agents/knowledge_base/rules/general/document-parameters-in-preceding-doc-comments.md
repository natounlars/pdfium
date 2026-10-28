---
name: pdfium/document-parameters-in-preceding-doc-comments
description: When documenting function parameters in declarations, describe parameter behavior in preceding doc comments above the function rather than inline in parameter lists
rubric: readability
severity: nit
---

**Rule.** Document function parameter behavior and preconditions in doc comments
(`// ...`) preceding the function declaration rather than placing inline
comments inside parameter lists. Reserve inline block comments
(`/*param_name=*/value`) for clarifying argument values at call sites.

**Why.** Inline comments inside parameter lists clutter function declarations
and break header formatting conventions. Placing parameter documentation in doc
comments above declarations keeps signatures clean and readable.

## Examples

Bad:

```cpp
uint32_t GetUserPermissions(/*return full permissions if unlocked by owner*/
                            bool get_owner_perms) const;
```

Good:

```cpp
// When `get_owner_perms` is true, returns full permissions if unlocked by
// owner.
uint32_t GetUserPermissions(bool get_owner_perms) const;
```
