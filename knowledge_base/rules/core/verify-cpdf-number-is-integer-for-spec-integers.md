---
name: pdfium/core/verify-cpdf-number-is-integer-for-spec-integers
description: When validating PDF dictionary entries or number objects required to be integers per specification, check CPDF_Number::IsInteger() rather than only checking pointer non-nullness
rubric: correctness
severity: should_fix
---

**Rule.** When validating PDF dictionary entries, stream attributes, or
CPDF_Number objects that the PDF specification mandates to be integers (such as
/Length1, /Length, or stream offsets), verify CPDF_Number::IsInteger() (e.g.
'!num || !num->IsInteger()'). Do not rely solely on checking that GetNumberFor()
returns non-null or calling GetInteger(), which silently truncates
floating-point numbers.

**Why.** CPDF_Number represents both integer and real (floating-point) PDF
numbers. Calling GetInteger() on a real CPDF_Number silently casts the
floating-point value to an integer, which accepts non-conforming PDF streams and
dictionary values where the PDF specification strictly requires integer objects.

## Examples

Bad:

```cpp
RetainPtr<const CPDF_Number> length1 =
    obj->GetDict()->GetNumberFor("Length1");
if (!length1) {
  return false;
}
int val = length1->GetInteger();
```

Good:

```cpp
RetainPtr<const CPDF_Number> length1 =
    obj->GetDict()->GetNumberFor("Length1");
if (!length1 || !length1->IsInteger()) {
  return false;
}
int val = length1->GetInteger();
```
