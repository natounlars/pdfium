---
name: pdfium/update-parameter-names-when-specializing-types
description: When refactoring, renaming, or specializing types or replacing opaque handles, update associated parameter, variable, and member names to reflect the new abstraction
rubric: readability
severity: should_fix
---

**Rule.** When renaming a class, struct, type alias, or core concept during
refactoring, specializing a generic base class (such as `CPDF_Object`) to a
concrete type (such as `CPDF_Dictionary`), or replacing legacy opaque handles or
generic types (such as `void*`, `FX_HANDLE`, or generic pointer tokens) with
named abstractions (such as `Continuation*`), update all associated function
parameter, local variable, and member field identifiers across declarations,
definitions, and call sites to reflect the new or concrete type. Do not retain
legacy generic names like `handle`, `pContext`, `pData`, `pObject`, or obsolete
type prefixes.

**Why.** Leaving parameter, variable, or member names derived from deprecated,
legacy, or generic base types (such as `handle` after replacing opaque pointers,
`pObject` after specializing to `CPDF_Dictionary`, or `pNewDesc` after renaming
`FontDesc` to `FontCacheEntry`) misleads readers about the object's actual type
and purpose, creates inconsistency between interface declarations and
implementations, and obscures code intent.

## Examples

Bad:

```cpp
// Retaining opaque handle name after replacing void*/FX_HANDLE with Continuation:
virtual bool ContinueDIBits(Continuation* handle, PauseIndicatorIface* pPause);

// Retaining generic identifier 'pObject' after specializing type to CPDF_Dictionary:
void SetSoftMask(RetainPtr<CPDF_Dictionary> pObject);

// Retaining old type name 'pNewDesc' after renaming FontDesc to FontCacheEntry:
RetainPtr<FontCacheEntry> AddFontCacheEntry(FixedSizeDataVector<uint8_t> data) {
  auto pNewDesc = pdfium::MakeRetain<FontCacheEntry>(std::move(data));
  return pNewDesc;
}
```

Good:

```cpp
// Parameter name updated to match the refactored named abstraction:
virtual bool ContinueDIBits(Continuation* continuation,
                            PauseIndicatorIface* pPause);

// Identifier name updated to 'pDict' / 'dict' matching the concrete type:
void SetSoftMask(RetainPtr<CPDF_Dictionary> pDict);

// Identifier name updated to 'new_entry' matching the renamed type:
RetainPtr<FontCacheEntry> AddFontCacheEntry(FixedSizeDataVector<uint8_t> data) {
  auto new_entry = pdfium::MakeRetain<FontCacheEntry>(std::move(data));
  return new_entry;
}
```
