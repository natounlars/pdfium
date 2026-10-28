---
name: pdfium/document-incidental-behavior-changes-in-cl-description
description: When bundling incidental behavioral changes, optimizations, or cleanups into refactoring CLs, explicitly document them in the CL description or separate them
rubric: readability
severity: should_fix
---

**Rule.** When bundling incidental behavioral modifications, optimizations, or
cleanups into a refactoring change, explicitly document all intentional behavior
changes in the CL description. Alternatively, separate functional changes,
optimizations, and cleanups into dedicated standalone CLs.

**Why.** Refactoring CLs are expected to preserve existing program semantics.
Silently bundling behavior changes or optimizations into refactorings obscures
semantic changes, makes regressions harder to bisect, and prevents reviewers and
future maintainers from evaluating the intentionality of modified behavior.

## Examples

Bad:

```cpp
CL description:
De-templatize StringPoolTemplate into concrete ByteStringPool.

// In diff:
ByteString ByteStringPool::Intern(const ByteString& str) {
  if (str.IsEmpty()) {
    return str;
  }
  return *pool_.insert(str).first;
}
```

Good:

```cpp
CL description:
De-templatize StringPoolTemplate into concrete ByteStringPool

- Remove unused Clear() method.
- Do not intern empty strings.

// In diff:
ByteString ByteStringPool::Intern(const ByteString& str) {
  if (str.IsEmpty()) {
    return str;
  }
  return *pool_.insert(str).first;
}
```
