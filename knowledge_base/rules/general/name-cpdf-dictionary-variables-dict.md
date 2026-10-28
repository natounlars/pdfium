---
name: pdfium/name-cpdf-dictionary-variables-dict
description: When declaring or naming variables and parameters for CPDF_Dictionary instances, use dict or <role>_dict rather than dictionary or Hungarian pDict
rubric: readability
severity: nit
---

**Rule.** When declaring local variables or function parameters for
CPDF_Dictionary instances (whether as raw pointers or RetainPtr handles), name
them dict or <role>_dict (e.g., root_dict, page_dict, annot_dict). Do not spell
out dictionary or use legacy Hungarian notation prefixes like pDict or
pDictionary.

**Why.** PDFium standardizes on dict (and <role>_dict suffixes) for
CPDF_Dictionary instances to adhere to Google C++ naming conventions and
maintain codebase-wide consistency across modules, avoiding legacy Hungarian
notation and redundant spelling variations.

## Examples

Bad:

```cpp
RetainPtr<const CPDF_Dictionary> dictionary =
    form_fill_env_->GetPDFDocument()->GetInfo();
const CPDF_Dictionary* pRootDict = doc->GetRoot();
```

Good:

```cpp
RetainPtr<const CPDF_Dictionary> dict =
    form_fill_env_->GetPDFDocument()->GetInfo();
const CPDF_Dictionary* root_dict = doc->GetRoot();
```
