---
name: pdfium/no-trailing-underscores-for-globals
description: When declaring mutable global or file-scope variables, use snake_case with a g_ prefix and omit trailing underscores, reserving trailing underscores for class members
rubric: readability
severity: nit
---

**Rule.** Do not use trailing underscores when naming global or file-scope
variables (including variables in anonymous namespaces). Reserve trailing
underscores exclusively for class data members (such as `member_variable_`), and
name mutable globals in `snake_case` with a `g_` prefix without a trailing
underscore (e.g., `g_foo`).

**Why.** Trailing underscores signal class member variables to readers
throughout the codebase. Using trailing underscores on global or file-scope
variables creates ambiguity about variable scope and ownership, whereas the `g_`
prefix without a trailing underscore clearly identifies mutable global state.

## Examples

Bad:

```cpp
namespace {
bool g_brotli_enabled_ = false;
int g_cache_size_ = 0;
}  // namespace
```

Good:

```cpp
namespace {
bool g_brotli_enabled = false;
int g_cache_size = 0;
}  // namespace
```
