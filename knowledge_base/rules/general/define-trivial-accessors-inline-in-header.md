---
name: pdfium/define-trivial-accessors-inline-in-header
description: When defining trivial non-virtual getters, setters, or predicates, define them inline in the header class declaration rather than out-of-line in source files
rubric: readability
severity: should_fix
---

**Rule.** Define trivial non-virtual accessors (getters, setters, and simple
boolean predicates that only read, assign, or compute a basic expression on
member variables) directly as inline one-liners within the header class
declaration rather than writing out-of-line definitions in .cc or .cpp source
files. Keep non-trivial methods, complex calculations, constructors,
destructors, and virtual functions out of line.

**Why.** Trivial accessors that merely inspect, update, or perform simple
expressions on member variables are concise and idiomatic to define inline in
the header. Inlining them eliminates unnecessary boilerplate across translation
units, keeps the class interface readable at a glance, and enables compiler
inlining optimizations without binary bloat or link-time optimization overhead.

## Examples

Bad:

```cpp
// In .h:
class CFX_SubstFont {
 public:
  void SetBrotli(bool enabled);
  int GetEstimatedStemV() const;
  bool IsBold() const;
};

// In .cpp:
void CFX_SubstFont::SetBrotli(bool enabled) {
  brotli_enabled_ = enabled;
}

int CFX_SubstFont::GetEstimatedStemV() const {
  return weight_ / 5;
}

bool CFX_SubstFont::IsBold() const {
  return weight_ == pdfium::kFontWeightBold;
}
```

Good:

```cpp
// In .h:
class CFX_SubstFont {
 public:
  void SetBrotli(bool enabled) { brotli_enabled_ = enabled; }
  int GetEstimatedStemV() const { return weight_ / 5; }
  bool IsBold() const { return weight_ == pdfium::kFontWeightBold; }
};
```
