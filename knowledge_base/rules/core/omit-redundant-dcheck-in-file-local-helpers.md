---
name: pdfium/core/omit-redundant-dcheck-in-file-local-helpers
description: When defining file-local or anonymous-namespace helper functions whose callers already verify non-null arguments, omit redundant DCHECK null assertions to reduce visual noise
rubric: readability
severity: should_fix
---

**Rule.** Omit redundant DCHECK(ptr) null assertions at the entry of file-local
static or anonymous-namespace helper functions when all call sites within the
translation unit already explicitly check and guarantee non-null pointers.

**Why.** When all local callers within the file already guarantee non-null
arguments before invocation, adding repetitive assertions in private helper
functions adds visual noise without providing additional safety or diagnostics.

## Examples

Bad:

```cpp
namespace {

std::pair<WideString, WideString> GetNodeLimits(CPDF_Array* limits) {
  DCHECK(limits);
  return {limits->GetUnicodeTextAt(0), limits->GetUnicodeTextAt(1)};
}

}  // namespace
```

Good:

```cpp
namespace {

std::pair<WideString, WideString> GetNodeLimits(CPDF_Array* limits) {
  return {limits->GetUnicodeTextAt(0), limits->GetUnicodeTextAt(1)};
}

}  // namespace
```
