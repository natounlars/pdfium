---
name: pdfium/avoid-type-erasure-in-consolidated-helpers
description: When refactoring common logic across typed getter or setter functions, avoid void* helpers with type discriminators; extract only the shared lookup preamble
rubric: design
severity: should_fix
---

**Rule.** When refactoring repetitive lookup or validation code across a family
of typed functions (such as getters/setters for distinct primitive types), do
not multiplex them into a single monolithic helper using untyped void*
out-pointers, type tag enums, and reinterpret_cast in switch statements.
Instead, extract only the genuinely shared container lookup, handle unwrapping,
or validation preamble into a helper returning the resolved object, leaving
type-specific extraction, validation, and assignment in the typed caller
functions.

**Why.** Consolidating distinct type operations into a monolithic void* helper
with type-discriminator enums strips compiler type safety, introduces runtime
casting errors via reinterpret_cast, and increases branching complexity by
coupling unrelated types into a single switch statement. Factoring out only the
common lookup and validation preamble preserves strict type safety while keeping
individual typed functions concise, reusable, and robust.

## Examples

Bad:

```cpp
// Bad: Multiplexing distinct typed getters into a void* helper with type tags.
bool GetParamValueHelper(FPDF_PAGEOBJECTMARK mark,
                         FPDF_BYTESTRING key,
                         void* out_value,
                         ParamValueType expected_type) {
  if (!out_value) return false;
  RetainPtr<const CPDF_Dictionary> pParams = GetMarkParamDict(mark);
  if (!pParams) return false;
  RetainPtr<const CPDF_Object> pObj = pParams->GetObjectFor(key);
  if (!pObj) return false;
  switch (expected_type) {
    case ParamValueType::kInt:
      *reinterpret_cast<int*>(out_value) = pObj->GetInteger();
      return true;
    case ParamValueType::kFloat:
      *reinterpret_cast<float*>(out_value) = pObj->GetNumber();
      return true;
  }
  return false;
}
```

Good:

```cpp
// Good: Extract only the shared lookup preamble; keep getters type-safe.
RetainPtr<const CPDF_Object> GetParamObject(void* out_value,
                                            FPDF_PAGEOBJECTMARK mark,
                                            FPDF_BYTESTRING key) {
  if (!out_value) return nullptr;
  RetainPtr<const CPDF_Dictionary> params = GetMarkParamDict(mark);
  return params ? params->GetObjectFor(key) : nullptr;
}

FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObjMark_GetParamIntValue(FPDF_PAGEOBJECTMARK mark,
                                 FPDF_BYTESTRING key,
                                 int* out_value) {
  RetainPtr<const CPDF_Object> obj = GetParamObject(out_value, mark, key);
  if (!obj || !obj->IsNumber()) return false;
  *out_value = obj->GetInteger();
  return true;
}
```
