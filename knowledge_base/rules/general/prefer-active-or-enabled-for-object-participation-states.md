---
name: pdfium/prefer-active-or-enabled-for-object-participation-states
description: When naming APIs, variables, or predicates describing whether an object participates in processing or rendering, prefer 'active' or 'enabled' over ambiguous 'used'
rubric: readability
severity: should_fix
---

**Rule.** Do not use ambiguous terms like 'used' or 'is_used' to describe
whether an object or entity participates in processing, layout, or rendering.
Prefer clear, unambiguous state terminology such as 'active' (IsActive(),
is_active_) or 'enabled' (IsEnabled(), is_enabled_) for predicate methods,
public API functions, parameters, and member variables.

**Why.** 'Used' is ambiguous because it can imply consumption ('used up') or
provenance ('not new'). In contrast, 'active' or 'enabled' explicitly and
accurately indicates whether an object is currently participating in document
processing, content generation, and rendering pipelines.

## Examples

Bad:

```cpp
// Ambiguous 'used' terminology for object participation in rendering/processing.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_GetIsUsed(FPDF_PAGEOBJECT page_object, FPDF_BOOL* used);

FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_SetIsUsed(FPDF_PAGEOBJECT page_object, FPDF_BOOL used);

class CPDF_PageObject {
 public:
  bool IsUsed() const { return is_used_; }
  void SetUsed(bool used) { is_used_ = used; }
 private:
  bool is_used_ = true;
};
```

Good:

```cpp
// Clear 'active' terminology indicating participation state.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_GetIsActive(FPDF_PAGEOBJECT page_object, FPDF_BOOL* active);

FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_SetIsActive(FPDF_PAGEOBJECT page_object, FPDF_BOOL active);

class CPDF_PageObject {
 public:
  bool IsActive() const { return is_active_; }
  void SetActive(bool active) { is_active_ = active; }
 private:
  bool is_active_ = true;
};
```
