---
name: pdfium/omit-legacy-c-prefix-in-class-names
description: When declaring new classes, structs, or type aliases, name them in standard PascalCase and omit legacy Foxit or MFC-style 'C' prefixes
rubric: readability
severity: should_fix
---

**Rule.** When defining new classes, structs, or type aliases, name them in
standard `PascalCase` without legacy Foxit or MFC-style `C` prefixes (e.g. use
`SkiaPngContext` or `PngDecoder` rather than `CSkiaPngContext` or
`CPngDecoder`). Do not propagate legacy prefixes (`C...`, `CFX_...`, `CPDF_...`)
to new types unless extending or specializing existing legacy type hierarchies
that mandate them.

**Why.** Legacy PDFium code inherited Foxit and MFC-style 'C' type prefixes, but
modern PDFium code follows Chromium and Google C++ style guides where types are
named in clean PascalCase without Hungarian or type-tag prefixes.

## Examples

Bad:

```cpp
// Bad: Adding legacy 'C' prefix to a new class definition.
class CSkiaPngContext final : public ProgressiveDecoderIface::Context {
 public:
  CSkiaPngContext();
  ~CSkiaPngContext() override;
};
```

Good:

```cpp
// Good: Standard PascalCase without legacy 'C' prefix.
class SkiaPngContext final : public ProgressiveDecoderIface::Context {
 public:
  SkiaPngContext();
  ~SkiaPngContext() override;
};
```
