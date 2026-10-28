---
name: pdfium/order-overrides-to-match-base-class
description: When declaring overridden virtual methods under a labeled base class group, declare them in the same order as in the base class
rubric: readability
severity: should_fix
---

**Rule.** In class declarations, group overridden virtual functions under a
comment identifying the base class and declare them in the same order as they
appear in the base class declaration. Do not arbitrarily reorder overrides
relative to their sequence in the parent interface.

**Why.** Preserving the base class declaration order within labeled override
groups makes it easier to navigate interface implementations, compare derived
classes against the parent interface, and spot missing or mismatched overrides.

## Examples

Bad:

```cpp
// BaseFont:
bool IsUnicodeCompatible() const override;
WideString UnicodeFromCharCode(uint32_t charcode) const override;
uint32_t CharCodeFromUnicode(wchar_t unicode) const override;
int GlyphFromCharCode(uint32_t charcode, bool* vert_glyph) override;
```

Good:

```cpp
// BaseFont:
bool IsUnicodeCompatible() const override;
int GlyphFromCharCode(uint32_t charcode, bool* vert_glyph) override;
WideString UnicodeFromCharCode(uint32_t charcode) const override;
uint32_t CharCodeFromUnicode(wchar_t unicode) const override;
```
