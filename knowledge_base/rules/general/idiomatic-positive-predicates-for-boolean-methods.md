---
name: pdfium/idiomatic-positive-predicates-for-boolean-methods
description: When naming boolean member variables, flags, getters, or predicates, prefer positive phrasing and standard prefixes over negative terms to prevent double-negative logic
rubric: readability
severity: nit
---

**Rule.** Name boolean member variables, flags, parameters, getters, and query
methods using positive phrasing and standard English predicate prefixes (e.g.,
UsesCTM() / m_bUsesCTM, IsCacheValid(), ShouldRegenerateCache(), IsValid(),
IsPrinting(), has_cache_). Avoid negative or inverted names (such as
IgnoresCTM(), NeedRecaching(), IsInvalid(), IsNotValid(), NotDrawing(),
no_cache_) that create confusing double-negative conditions like if
(!IgnoresCTM()) or if (!NotDrawing()) at call sites. Invert positive predicates
with ! when checking the negative condition.

**Why.** Framing boolean flags, predicates, and accessors as positive assertions
avoids confusing negated logic and double negatives at call sites (e.g.,
!NotDrawing() or !IgnoresCTM()), reducing cognitive load and keeping branching
logic intuitive and consistent across the codebase.

## Examples

Bad:

```cpp
// Negative query methods and flags create confusing double negatives:
bool Entry::NeedRecaching(const CFX_Size& size) const {
  return m_bCached && m_nCurSize != size;
}
if (cached_bitmap && !NeedRecaching(size)) {
  UseCachedBitmap();
}

bool IgnoresCTM() const { return m_bIgnoreCTM; }
bool m_bIgnoreCTM = false;
if (!pPathObj->IgnoresCTM()) {
  ApplyCTM();
}

// Negative method naming creates double negatives at call sites:
bool NotDrawing() const;
if (!NotDrawing()) {
  RenderImage();
}
```

Good:

```cpp
// Positive query methods and flags simplify conditional logic:
bool Entry::IsCacheValid(const CFX_Size& size) const {
  return m_bCached && m_nCurSize == size;
}
if (cached_bitmap && IsCacheValid(size)) {
  UseCachedBitmap();
}

bool UsesCTM() const { return m_bUsesCTM; }
bool m_bUsesCTM = true;
if (pPathObj->UsesCTM()) {
  ApplyCTM();
}

// Positive method naming keeps call sites clear and intuitive:
bool IsPrinting() const;
if (IsPrinting()) {
  RenderImage();
}
```
