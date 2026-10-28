---
name: pdfium/document-defense-in-depth-rationale-for-checked-arithmetic
description: When using safe numeric types alongside comments asserting calculations cannot overflow, clarify in the comment that checked arithmetic provides defense in depth
rubric: readability
severity: nit
---

**Rule.** When using safe integer types (such as `FX_SAFE_INT32`,
`FX_SAFE_UINT32`, `FX_SAFE_SIZE_T`, or `pdfium::CheckedNumeric<T>`) for defense
in depth alongside comments or invariants asserting that an operation cannot
overflow, clarify in the comment that the checked arithmetic wrapper is
explicitly used to guarantee the invariant holds. Avoid unaccompanied 'cannot
overflow' comments that appear contradictory when immediately followed by
overflow-checked types.

**Why.** Comments asserting that an arithmetic operation cannot overflow can
confuse readers and maintainers when safe integer wrappers are used immediately
below them. Clarifying that checked arithmetic is intentionally employed as
defense in depth resolves ambiguity and confirms both the domain invariant and
the overflow safeguard are deliberate.

## Examples

Bad:

```cpp
// |nMaxColors| will not overflow since |nComponents| is limited in size.
const uint32_t nComponents = ComponentCount();
DCHECK(fxcodec::IccTransform::IsValidIccComponents(nComponents));
FX_SAFE_INT32 safe_nMaxColors = 1;
```

Good:

```cpp
// |nMaxColors| will not overflow since |nComponents| is limited in size,
// but use FX_SAFE_INT32 to ensure this condition holds as defense in depth.
const uint32_t nComponents = ComponentCount();
DCHECK(fxcodec::IccTransform::IsValidIccComponents(nComponents));
FX_SAFE_INT32 safe_nMaxColors = 1;
```
