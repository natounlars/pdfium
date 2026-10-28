---
name: pdfium/prefer-direct-as-call-over-is-check-before-downcast
description: When downcasting or retrieving subclass data from polymorphic objects, call As<Type>(), To<Type>(), or polymorphic getters directly instead of checking Is<Type>() or type discriminators
rubric: readability
severity: should_fix
---

**Rule.** When downcasting polymorphic objects (such as `CPDF_PageObject`,
`CPDF_Font`, or `CPDF_Object`) or retrieving subclass data (such as via
`CPDF_ColorSpace::GetIccProfile()`), invoke `As<Type>()` or the polymorphic
getter directly and check the returned pointer or `RetainPtr` for null rather
than checking `Is<Type>()`, `GetType()`, or `GetFamily()` first. For objects
with dedicated downcasting helpers (such as `CPDF_Object` with `ToStream()`,
`ToDictionary()`, `ToArray()`, etc.), use the `To<Type>()` helper directly
instead of compound `!obj || !obj->Is<Type>()` checks and `obj->As<Type>()`
calls.

**Why.** `Is<Type>()` methods are thin wrappers around `As<Type>()` (e.g.
returning `!!As<Type>()`), and base-class polymorphic getters (like
`CPDF_ColorSpace::GetIccProfile()`) return `nullptr` by default for unsupported
families or subclasses. Pre-checking with `Is<Type>()`, `GetType()`, or
`GetFamily()` performs redundant type inspections and creates unnecessary branch
nesting. Using `To<Type>()` helpers or calling `As<Type>()` and polymorphic
getters directly handles null input and type downcasting in a single concise
step.

## Examples

Bad:

```cpp
// Redundant IsText() check before downcast:
if (!page_obj->IsText()) {
  continue;
}
const CPDF_TextObject* text = page_obj->AsText();

// Redundant null check and IsStream() before downcast:
if (!obj || !obj->IsStream()) {
  return false;
}
size_t size = obj->AsStream()->GetRawSize();

// Redundant family check before polymorphic getter:
if (!color_space ||
    color_space->GetFamily() != CPDF_ColorSpace::Family::kICCBased) {
  return false;
}
RetainPtr<CPDF_IccProfile> icc_profile = color_space->GetIccProfile();
```

Good:

```cpp
// Call AsText() directly and check for null:
const CPDF_TextObject* text = page_obj->AsText();
if (!text) {
  continue;
}

// Use ToStream() helper to handle null and downcast in one step:
const CPDF_Stream* stream = ToStream(obj);
if (!stream) {
  return false;
}
size_t size = stream->GetRawSize();

// Call polymorphic getter directly and check returned pointer:
if (!color_space) {
  return false;
}
RetainPtr<CPDF_IccProfile> icc_profile = color_space->GetIccProfile();
if (!icc_profile || !icc_profile->IsValid()) {
  return false;
}
```
