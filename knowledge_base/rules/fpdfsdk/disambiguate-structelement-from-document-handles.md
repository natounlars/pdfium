---
name: pdfium/fpdfsdk/disambiguate-structelement-from-document-handles
description: When naming structure element variables (FPDF_STRUCTELEMENT or CPDF_StructElement), avoid 'document' and use disambiguated names like 'struct_doc' to prevent confusion with PDF document handles
rubric: readability
severity: nit
---

**Rule.** Do not name structure tree element variables (such as
FPDF_STRUCTELEMENT or CPDF_StructElement) simply 'document' or 'doc', even when
representing a Document-level structure element node. Use disambiguated
identifiers such as 'struct_doc', 'doc_elem', or 'struct_elem' to prevent
confusion with PDF document handles.

**Why.** In PDFium source and test suites, 'document' and 'doc' standardly
designate FPDF_DOCUMENT, CPDF_Document, or test fixture document handles.
Reusing these names for structure element tree nodes causes ambiguity regarding
which object type is being referenced or manipulated.

## Examples

Bad:

```cpp
FPDF_STRUCTELEMENT document =
    FPDF_StructTree_GetChildAtIndex(struct_tree.get(), 0);
```

Good:

```cpp
FPDF_STRUCTELEMENT struct_doc =
    FPDF_StructTree_GetChildAtIndex(struct_tree.get(), 0);
```
