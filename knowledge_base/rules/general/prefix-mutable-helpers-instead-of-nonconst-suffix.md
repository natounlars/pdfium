---
name: pdfium/prefix-mutable-helpers-instead-of-nonconst-suffix
description: When defining helper, conversion, or accessor functions returning mutable pointers or references, prefix with Mutable instead of appending _NonConst
rubric: readability
severity: nit
---

**Rule.** When naming helper, conversion, or accessor functions that return a
non-const pointer, reference, or wrapper to an underlying object, use a Mutable
prefix (e.g., MutableXFromY() or GetMutableX()) rather than appending a
_NonConst or _non_const suffix.

**Why.** Consistent naming across PDFium uses Mutable prefixes (such as
GetMutableDict() or MutableCPDFPageObjHolderFromFPDFFormObject()) to distinguish
non-const access from const overloads and helpers. Avoiding _NonConst suffixes
maintains idiomatic and uniform function naming.

## Examples

Bad:

```cpp
// Anti-pattern: using a _NonConst suffix for mutable converters or getters.
CPDF_PageObjectHolder* CPDFPageObjHolderFromFPDFFormObject_NonConst(
    FPDF_PAGEOBJECT page_object);

CPDF_Dictionary* GetDict_NonConst();
```

Good:

```cpp
// Idiomatic: prefixing mutable converters and accessors with Mutable.
CPDF_PageObjectHolder* MutableCPDFPageObjHolderFromFPDFFormObject(
    FPDF_PAGEOBJECT page_object);

CPDF_Dictionary* GetMutableDict();
```
