---
name: pdfium/core/use-standard-font-attribute-predicate-names
description: When defining boolean attribute query methods on font or face classes, use standard predicate names like IsBold() rather than adding extraneous qualifiers
rubric: readability
severity: should_fix
---

**Rule.** When defining boolean query methods on font, typeface, and
font-substitution classes (such as CFX_Font, CFX_Face, and CFX_SubstFont), use
standard concise predicate names like IsBold(), IsItalic(), IsFixedWidth(), or
IsSymbolic(). Avoid adding extraneous or ad-hoc qualifiers (such as
IsForceBold()) when querying whether a font attribute or weight satisfies
standard style criteria.

**Why.** Using standard and consistent predicate names across related font
classes provides a uniform API to callers, avoids ambiguity regarding what
attribute is evaluated, and prevents proliferation of ad-hoc method aliases
across the graphics engine.

## Examples

Bad:

```cpp
class CFX_SubstFont {
 public:
  // Bad: Non-standard predicate name with extraneous qualifier.
  bool IsForceBold() const { return weight_ == pdfium::kFontWeightBold; }

 private:
  int weight_ = 0;
};
```

Good:

```cpp
class CFX_SubstFont {
 public:
  // Good: Consistent with standard IsBold() predicate across font and face classes.
  bool IsBold() const { return weight_ == pdfium::kFontWeightBold; }

 private:
  int weight_ = 0;
};
```
