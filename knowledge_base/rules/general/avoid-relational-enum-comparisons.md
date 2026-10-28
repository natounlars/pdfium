---
name: pdfium/avoid-relational-enum-comparisons
description: When checking enum values or filtering subsets without inherently ordered semantics, use explicit equality checks, switches, or helper predicates instead of relational operators
rubric: readability
severity: should_fix
---

**Rule.** Do not use relational operators (`<`, `<=`, `>`, `>=`) on enum values
or their underlying converted constants to test whether an enum falls into a
category or subset unless the enum has documented, inherently ordered numeric
semantics. Compare specific enum values directly using explicit equality
(`==`/`!=`), use `switch` statements, or encapsulate category tests in dedicated
helper predicates.

**Why.** Relational comparisons on enum values implicitly rely on enumerator
declaration order or third-party enum integer assignments. Reordering
enumerators, inserting new values, or changing underlying mappings can silently
break relational comparison logic. Explicit equality checks, switch statements,
and named helper predicates prevent fragile ordering dependencies and clearly
document domain intent.

## Examples

Bad:

```cpp
// Fragile: depends on enumerator declaration order.
bool IsModeNonLCD(FontAntiAliasingMode mode) {
  return mode < FontAntiAliasingMode::kLcd;
}

// Fragile: compares against converted underlying library constants.
if (anti_alias < GetFTRenderMode(AARenderMode::kLCD)) {
  AdjustGlyphSpace(&glyphs);
}
```

Good:

```cpp
bool IsModeNonLCD(FontAntiAliasingMode mode) {
  return mode == FontAntiAliasingMode::kNormal ||
         mode == FontAntiAliasingMode::kLight ||
         mode == FontAntiAliasingMode::kMono;
}

if (IsModeNonLCD(anti_alias)) {
  AdjustGlyphSpace(&glyphs);
}
```
