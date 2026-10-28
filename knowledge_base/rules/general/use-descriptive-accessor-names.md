---
name: pdfium/use-descriptive-accessor-names
description: When declaring class or struct accessor methods, use descriptive names that convey the semantic purpose of the property instead of terse abbreviations like pt()
rubric: readability
severity: should_fix
---

**Rule.** When defining accessor or getter methods on classes and structs, use
descriptive names that clearly convey the semantic meaning and purpose of the
returned value (such as `start_location()`). Avoid overly terse, ambiguous, or
cryptic abbreviations (such as `pt()`, `sz()`, or `idx()`) that force callers to
guess what property or coordinate is returned.

**Why.** Terse abbreviations obscure what property, coordinate, or dimension is
being accessed and make call sites ambiguous. Descriptive accessor names make
class interfaces self-documenting and prevent confusion between different
coordinates, measurements, or states.

## Examples

Bad:

```cpp
class CPVT_Word {
 public:
  const CFX_PointF& pt() const { return location_; }
  float sz() const { return font_size_; }
};
```

Good:

```cpp
class CPVT_Word {
 public:
  const CFX_PointF& start_location() const { return location_; }
  float font_size() const { return font_size_; }
};
```
