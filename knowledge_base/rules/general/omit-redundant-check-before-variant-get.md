---
name: pdfium/omit-redundant-check-before-variant-get
description: When accessing variant alternatives using std::get or absl::get, omit redundant DCHECK or CHECK assertions verifying the active type immediately before get
rubric: readability
severity: nit
---

**Rule.** Do not add redundant DCHECK() or CHECK() assertions (such as verifying
std::holds_alternative<T>() or Is*() state predicates) immediately prior to
accessing a variant with std::get<T>() or absl::get<T>(). Rely on std::get<T>()
directly, as it already validates the active alternative tag and aborts or
throws on type mismatches.

**Why.** std::get<T>() and absl::get<T>() perform runtime tag validation on the
variant and fail hard on type mismatches. Preceding the getter with a manual tag
assertion adds duplicate checking and visual clutter without providing extra
safety.

## Examples

Bad:

```cpp
DCHECK(IsMemoryBased());
return std::get<DataVector<uint8_t>>(data_).size();
```

Good:

```cpp
return std::get<DataVector<uint8_t>>(data_).size();
```
