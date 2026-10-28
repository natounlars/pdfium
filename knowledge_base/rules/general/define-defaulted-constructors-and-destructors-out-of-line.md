---
name: pdfium/define-defaulted-constructors-and-destructors-out-of-line
description: When declaring defaulted constructors, copy/move assignment operators, or destructors in header files, provide the = default definitions out-of-line in the corresponding .cpp source file.
rubric: readability
severity: should_fix
---

**Rule.** Define defaulted constructors, copy/move assignment operators, and
destructors out-of-line in the matching implementation (.cpp) file using '=
default;', rather than inlining '= default;' inside header declarations. Declare
only member prototypes in the header (.h) file and provide the '= default;'
definition in the source file.

**Why.** Inlining constructor, destructor, and assignment operator
implementations in header files forces the compiler to emit inline code in every
translation unit that includes the header, increasing binary size and build
times. Moving definitions to the .cpp file reduces compilation dependencies and
avoids Clang plugin warnings for non-trivial types.

## Examples

Bad:

```cpp
// In cpvt_wordinfo.h:
struct CPVT_WordInfo {
  CPVT_WordInfo(const CPVT_WordInfo& word) = default;
  ~CPVT_WordInfo() = default;
  CPVT_WordInfo& operator=(const CPVT_WordInfo& word) = default;
};
```

Good:

```cpp
// In cpvt_wordinfo.h:
struct CPVT_WordInfo {
  CPVT_WordInfo(const CPVT_WordInfo& word);
  ~CPVT_WordInfo();
  CPVT_WordInfo& operator=(const CPVT_WordInfo& word);
};

// In cpvt_wordinfo.cpp:
CPVT_WordInfo::CPVT_WordInfo(const CPVT_WordInfo& word) = default;
CPVT_WordInfo::~CPVT_WordInfo() = default;
CPVT_WordInfo& CPVT_WordInfo::operator=(const CPVT_WordInfo& word) = default;
```
