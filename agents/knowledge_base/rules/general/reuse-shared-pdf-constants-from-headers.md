---
name: pdfium/reuse-shared-pdf-constants-from-headers
description: When querying, setting, or removing PDF dictionary keys and spec names, reuse shared constants from constants/ headers instead of local string literals
rubric: readability
severity: should_fix
---

**Rule.** When querying, inserting, removing, or checking PDF specification
dictionary keys and standard object names (such as catalog, annotation, font, or
form field entries), use the shared inline constexpr constants from the
constants/ headers (such as pdfium::catalog::kAcroForm from constants/catalog.h
or pdfium::form_fields::kFT from constants/form_fields.h). Avoid defining
file-scope constexpr char constants, local string variables, or passing ad-hoc
raw string literals for standard specification keys.

**Why.** PDFium centralizes standard PDF specification dictionary keys, names,
and flags under constants/*.h. Reusing these shared definitions prevents
duplicate string constants across translation units, avoids subtle typos in
dictionary key names, and makes standard PDF keys consistent across all
subsystems.

## Examples

Bad:

```cpp
namespace {
constexpr char kAcroForm[] = "AcroForm";
}  // namespace

RetainPtr<CPDF_Dictionary> acro_form =
    root->GetMutableDictFor(kAcroForm);
root->RemoveFor("AcroForm");
```

Good:

```cpp
#include "constants/catalog.h"

RetainPtr<CPDF_Dictionary> acro_form =
    root->GetMutableDictFor(pdfium::catalog::kAcroForm);
root->RemoveFor(pdfium::catalog::kAcroForm);
```
