---
name: pdfium/public/document-public-api-index-parameter-bounds
description: When documenting index or position parameters in public C API headers (`public/*.h`), specify valid bounds, boundary behavior like appending at count, and error returns
rubric: readability
severity: should_fix
---

**Rule.** In public C API header comments (`public/*.h`), explicitly document
the valid range, boundary conditions, and failure semantics for index or
position parameters. For indexed getters, specify that `|index|` must be
strictly less than the corresponding count accessor's return value. For
insertion or mutation functions, explicitly state what occurs at the boundary
(such as `|index|` equal to the current count appending to the collection)
versus when `|index|` exceeds the count or is negative.

**Why.** Public C API handles are opaque, and external embedders rely entirely
on header documentation to understand API contracts. Clearly documenting index
bounds, boundary behavior (like appending), and error returns prevents
off-by-one bugs, invalid queries, and incorrect assumptions about failure modes.

## Examples

Bad:

```cpp
//   index - The index for the child, 0-based.
FPDF_EXPORT FPDF_STRUCTELEMENT_ATTR_VALUE FPDF_CALLCONV
FPDF_StructElement_Attr_GetChildAtIndex(FPDF_STRUCTELEMENT_ATTR_VALUE value,
                                        int index);

//   index - The index position to insert the object at.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPage_InsertObjectAtIndex(FPDF_PAGE page,
                             FPDF_PAGEOBJECT page_object,
                             size_t index);
```

Good:

```cpp
//   index - The index for the child, 0-based. Must be less than
//           the FPDF_StructElement_Attr_CountChildren() return value.
FPDF_EXPORT FPDF_STRUCTELEMENT_ATTR_VALUE FPDF_CALLCONV
FPDF_StructElement_Attr_GetChildAtIndex(FPDF_STRUCTELEMENT_ATTR_VALUE value,
                                        int index);

//   index - The index position to insert the object at. If index equals
//           the current object count, the object is appended to the end.
//           If index is greater than the object count, returns false.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPage_InsertObjectAtIndex(FPDF_PAGE page,
                             FPDF_PAGEOBJECT page_object,
                             size_t index);
```
