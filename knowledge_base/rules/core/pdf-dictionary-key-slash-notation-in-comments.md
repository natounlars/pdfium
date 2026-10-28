---
name: pdfium/core/pdf-dictionary-key-slash-notation-in-comments
description: When referring to PDF dictionary keys or name objects in comments, use exact PDF name syntax with a leading slash like "/ColorSpace" instead of generic prose
rubric: readability
severity: nit
---

**Rule.** In comments referring to PDF dictionary keys or PDF Name objects, use
the exact PDF specification name syntax with a leading slash (such as
`"/ColorSpace"` or `/ColorSpace`) rather than generic prose descriptions (such
as "color space entry").

**Why.** Using the exact PDF name notation with a leading slash distinguishes
formal PDF dictionary keys and name objects from general concepts or variable
names, making code comments unambiguous and easy to cross-reference with the PDF
specification (ISO 32000).

## Examples

Bad:

```cpp
// Called only when the PDF's image object contains a color space entry.
RetainPtr<const CPDF_Object> color_space = dict->GetObjectFor("ColorSpace");
```

Good:

```cpp
// Called only when the PDF's image object contains a "/ColorSpace" entry.
RetainPtr<const CPDF_Object> color_space = dict->GetObjectFor("ColorSpace");
```
