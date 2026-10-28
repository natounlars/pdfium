---
name: pdfium/remove-dead-code-and-debugger-hooks
description: When writing source or test code, do not leave dead, unreachable, or dummy branches to force debugger symbol linkage or retain unused variables.
rubric: readability
severity: should_fix
---

**Rule.** Do not commit dead, unreachable, or dummy code blocks into source or
test files. In particular, do not add artificial conditional checks (such as
`#ifdef SK_DEBUG` / `if (!ptr)` blocks) solely to force the linker to retain
symbols for interactive debugger sessions, nor leave unused scaffolding.

**Why.** Dead branches and artificial debugger hooks introduce misleading
control flow, clutter the codebase, and can trigger dead-code or unused-symbol
compiler warnings. Modern build tools and debug symbols should be used for
debugging rather than cluttering production or test code with dummy branches.

## Examples

Bad:

```cpp
#if defined(SK_DEBUG)
  if (!driver) {
    // Force dump method to be linked in so it can be called from debugger.
    driver->Dump();
  }
#endif
```

Good:

```cpp
// Avoid dummy or unreachable branches; invoke methods only where needed
// for actual test assertions or runtime behavior.
```
