---
name: pdfium/prefer-null-state-scoped-handle-over-optional
description: When returning RAII or scoped handle types with boolean conversion, provide a default null constructor and return the handle directly instead of std::optional
rubric: readability
severity: should_fix
---

**Rule.** When an RAII wrapper or scoped handle type has an operator bool()
conversion, provide a default constructor that initializes it to an invalid/null
state. Return the scoped handle directly from functions instead of wrapping it
in std::optional<T>, allowing callers to check validity directly with if
(!handle) or ASSERT_TRUE(handle).

**Why.** Scoped handle types already provide internal null/invalid
representation and boolean testability. Wrapping them in std::optional<T>
introduces redundant indirection, extra .has_value() checks, and double-null
state ambiguity.

## Examples

Bad:

```cpp
std::optional<ScopedPage> SetUpPage() {
  ScopedPage page = LoadScopedPage(0);
  if (!page) {
    return std::nullopt;
  }
  return page;
}

// Caller:
std::optional<ScopedPage> page = SetUpPage();
ASSERT_TRUE(page.has_value());
```

Good:

```cpp
ScopedPage SetUpPage() {
  ScopedPage page = LoadScopedPage(0);
  if (!page) {
    return ScopedPage();
  }
  return page;
}

// Caller:
ScopedPage page = SetUpPage();
ASSERT_TRUE(page);
```
