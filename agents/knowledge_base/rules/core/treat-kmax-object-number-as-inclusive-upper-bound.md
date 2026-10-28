---
name: pdfium/core/treat-kmax-object-number-as-inclusive-upper-bound
description: When validating object numbers against CPDF_Parser::kMaxObjectNumber, treat it as an inclusive upper bound and reject values with > instead of >=
rubric: correctness
severity: should_fix
---

**Rule.** When validating PDF object numbers against
CPDF_Parser::kMaxObjectNumber, treat the constant as an inclusive upper bound
([0, CPDF_Parser::kMaxObjectNumber]). Reject invalid object numbers using >
CPDF_Parser::kMaxObjectNumber (or accept with <= CPDF_Parser::kMaxObjectNumber),
and avoid >= checks that erroneously reject objects at the maximum allowed
object number.

**Why.** CPDF_Parser::kMaxObjectNumber defines the maximum valid object number
in the inclusive range [0, CPDF_Parser::kMaxObjectNumber]. Using >= introduces
an off-by-one boundary error that rejects valid objects at the maximum limit and
creates inconsistent validation checks across parser components.

## Examples

Bad:

```cpp
if (dwFirstSharedObjNum >= CPDF_Parser::kMaxObjectNumber) {
  return false;
}
```

Good:

```cpp
if (dwFirstSharedObjNum > CPDF_Parser::kMaxObjectNumber) {
  return false;
}
```
