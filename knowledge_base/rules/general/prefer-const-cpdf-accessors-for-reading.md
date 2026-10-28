---
name: pdfium/prefer-const-cpdf-accessors-for-reading
description: When reading or inspecting PDF objects without modifying them, prefer const accessors (and pdfium::WrapRetain for RetainPtr<const T>) over GetMutable* counterparts
rubric: readability
severity: should_fix
---

**Rule.** When reading, querying, or returning PDF objects without modifying
them, call const accessors (such as `GetDictFor()`, `GetArrayFor()`,
`GetStreamFor()`, `GetObjectFor()`, `GetDirectObjectAt()`, `GetDictAt()`,
`GetArrayAt()`, or `GetRoot()`)—wrapping the result in `pdfium::WrapRetain()`
when constructing or returning `RetainPtr<const T>` from a raw pointer—rather
than calling mutable accessors (such as `GetMutableDictFor()`,
`GetMutableArrayFor()`, `GetMutableStreamFor()`, `GetMutableDirectObjectAt()`,
or `GetMutableRoot()`). Reserve `GetMutable*` methods strictly for code paths
that actually mutate the retrieved object.

**Why.** Calling mutable accessors (`GetMutable*`) for read-only operations or
solely to obtain a `RetainPtr` violates const-correctness, obscures intent, and
bypasses compiler protections against unintended mutations. Using const
accessors and `RetainPtr<const T>` (via `pdfium::WrapRetain()` when needed)
clearly communicates read-only intent and enforces immutability at compile time.

## Examples

Bad:

```cpp
// Bad: Calling GetMutable* accessors solely for read-only inspection
RetainPtr<CPDF_Dictionary> acro_dict =
    doc->GetMutableRoot()->GetMutableDictFor("AcroForm");
RetainPtr<CPDF_Array> fields = acro_dict->GetMutableArrayFor("Fields");
EXPECT_GT(fields->size(), 0u);

// Bad: Calling GetMutable* solely to obtain a RetainPtr<const T>
RetainPtr<const CPDF_Object> Search(...) {
  return pNames->GetMutableDirectObjectAt(index);
}
```

Good:

```cpp
// Good: Use const accessors returning RetainPtr<const T> or const T*
RetainPtr<const CPDF_Dictionary> acro_dict =
    doc->GetMutableRoot()->GetDictFor("AcroForm");
RetainPtr<const CPDF_Array> fields = acro_dict->GetArrayFor("Fields");
EXPECT_GT(fields->size(), 0u);

// Good: Wrap const accessor with WrapRetain() to obtain RetainPtr<const T>
RetainPtr<const CPDF_Object> Search(...) {
  return pdfium::WrapRetain(pNames->GetDirectObjectAt(index));
}
```
