---
name: pdfium/fpdfsdk/omit-redundant-null-checks-before-fpdf-handle-conversions
description: When returning public FPDF handles from internal CPDF objects using conversion helpers, omit redundant intermediate null checks and return helper invocations directly
rubric: readability
severity: nit
---

**Rule.** In public FPDF API implementations (`fpdfsdk/`), do not write explicit
intermediate null checks or temporary variables when converting and returning
public FPDF handles from internal objects via conversion helpers (such as
`FPDFAttachmentFromCPDFObject()`, `FPDFPageObjectFromCPDFPageObject()`, or
`FPDFBookmarkFromCPDFDictionary()`). Return the conversion helper call directly
on the accessor expression, as the helpers safely evaluate null pointers to
`nullptr`.

**Why.** Public handle conversion helpers in `fpdfsdk/cpdfsdk_helpers.h` are
inline pointer cast wrappers (`reinterpret_cast`) that safely map `nullptr`
inputs to `nullptr`. Explicit intermediate null checks (`if (!pObj) return
nullptr;`) and temporary `RetainPtr` or raw pointer local variables add
unnecessary boilerplate.

## Examples

Bad:

```cpp
RetainPtr<CPDF_Object> obj = annot_dict->GetMutableDirectObjectFor("FS");
if (!obj) {
  return nullptr;
}
return FPDFAttachmentFromCPDFObject(obj);
```

Good:

```cpp
return FPDFAttachmentFromCPDFObject(
    annot_dict->GetMutableDirectObjectFor("FS"));
```
