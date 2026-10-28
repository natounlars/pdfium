---
name: pdfium/return-from-search-loop-directly
description: When locating matching elements in a search loop, return the result directly upon match instead of assigning to a temporary variable and breaking
rubric: readability
severity: nit
---

**Rule.** When searching a collection, array, or range in a loop for a matching
element, return the result directly upon finding a match rather than assigning
it to an outer temporary variable and breaking out of the loop. Place the
fallback return value (such as `nullptr`, `false`, `std::nullopt`, or `{}`)
immediately after the loop, unless post-loop processing or cleanup is strictly
required.

**Why.** Returning directly from the search loop simplifies control flow,
eliminates mutable temporary state outside the loop, and removes redundant
assignments and `break` statements.

## Examples

Bad:

```cpp
RetainPtr<const CPDF_Dictionary> queried_ocg = nullptr;
for (size_t i = 0; i < ocg_array->size(); ++i) {
  const CPDF_Dictionary* ocg_dict = ocg_array->GetDictAt(i);
  if (ocg_dict && ocg_dict->GetByteStringFor("Type") == "OCG") {
    ByteString ocg_name = ocg_dict->GetByteStringFor("Name");
    if (name == ocg_name.c_str()) {
      queried_ocg = RetainPtr(ocg_dict);
      break;
    }
  }
}
return queried_ocg;
```

Good:

```cpp
for (size_t i = 0; i < ocg_array->size(); ++i) {
  const CPDF_Dictionary* ocg_dict = ocg_array->GetDictAt(i);
  if (ocg_dict && ocg_dict->GetByteStringFor("Type") == "OCG") {
    ByteString ocg_name = ocg_dict->GetByteStringFor("Name");
    if (name == ocg_name.c_str()) {
      return RetainPtr(ocg_dict);
    }
  }
}
return nullptr;
```
