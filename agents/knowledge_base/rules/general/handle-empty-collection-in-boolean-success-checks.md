---
name: pdfium/handle-empty-collection-in-boolean-success-checks
description: When returning boolean success from collection iteration using an any-success accumulator, handle empty collections so valid zero-item inputs do not falsely fail
rubric: correctness
severity: should_fix
---

**Rule.** When determining overall boolean success by iterating through a
collection and tracking whether any item succeeded (such as with an
`any_success` flag), ensure that empty collections are handled appropriately. If
having zero items is considered a valid no-op rather than an error condition,
check `collection.empty()` explicitly (e.g., via an early return or `return
collection.empty() || any_success;`) so that valid empty inputs do not falsely
report failure.

**Why.** An unhandled empty collection skips loop iterations and leaves the
success accumulator as `false`. If an empty input is a benign no-op rather than
a failure, returning the accumulator directly falsely reports an error to
callers and triggers unnecessary fallback or error-handling paths.

## Examples

Bad:

```cpp
bool CFX_FolderFontInfo::EnumFontList(CFX_FontMapper* pMapper) {
  bool any_success = false;
  for (const auto& path : path_list_) {
    if (ScanPath(pMapper, path)) {
      any_success = true;
    }
  }
  return any_success;
}
```

Good:

```cpp
bool CFX_FolderFontInfo::EnumFontList(CFX_FontMapper* pMapper) {
  bool any_success = false;
  for (const auto& path : path_list_) {
    if (ScanPath(pMapper, path)) {
      any_success = true;
    }
  }
  return path_list_.empty() || any_success;
}
```
