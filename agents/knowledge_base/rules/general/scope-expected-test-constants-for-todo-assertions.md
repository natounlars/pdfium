---
name: pdfium/scope-expected-test-constants-for-todo-assertions
description: When defining expected constants in tests with scoped blocks and bug TODOs, declare them at test function scope to cover future assertions
rubric: readability
severity: should_fix
---

**Rule.** In tests using nested block scopes to manage object lifetimes or
document rendering passes, declare expected constants (such as golden checksums,
expectation names, or dimensions) at the outer test function scope if they are
referenced across multiple blocks or by future assertions documented in TODO
comments. Do not confine shared or future expected constants inside an initial
inner block scope.

**Why.** Tests often structure sequential operations in nested blocks so that
scoped resources (such as bitmaps or pages) are cleanly destroyed between steps.
Scoping expected constants at the test function level makes them accessible
across all steps and ensures that TODO comments describing expected post-bug-fix
behavior can directly reference and immediately use the expected values.

## Examples

Bad:

```cpp
{
  const char* removed_checksum = []() { ... }();
  ScopedFPDFBitmap bitmap = RenderLoadedPage(page.get());
  CompareBitmap(bitmap.get(), 200, 300, removed_checksum);
}
{
  // TODO(crbug.com/1234): The saved result should match `removed_checksum`.
  CompareBitmap(bitmap.get(), 200, 300, wrong_checksum);
}
```

Good:

```cpp
const char* removed_checksum = []() { ... }();
{
  ScopedFPDFBitmap bitmap = RenderLoadedPage(page.get());
  CompareBitmap(bitmap.get(), 200, 300, removed_checksum);
}
{
  // TODO(crbug.com/1234): The saved result should match `removed_checksum`.
  CompareBitmap(bitmap.get(), 200, 300, wrong_checksum);
}
```
