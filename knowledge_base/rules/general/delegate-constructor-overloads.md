---
name: pdfium/delegate-constructor-overloads
description: When defining constructor overloads with default or forwarded values, delegate to a canonical constructor rather than duplicating member initialization
rubric: readability
severity: nit
---

**Rule.** When a constructor overload can be expressed by forwarding arguments
or passing default values to another constructor of the same class, use
delegating constructors rather than duplicating member initialization lists.
Consolidate initialization logic in the canonical constructor to ensure
consistent field initialization and avoid maintenance drift.

**Why.** Duplicating member initialization across constructor overloads creates
redundant boilerplate and risks initialization drift when member variables are
modified or added. Constructor delegation centralizes initialization in one
canonical constructor.

## Examples

Bad:

```cpp
CFX_GlyphBitmap::CFX_GlyphBitmap(int left, int top)
    : left_(left),
      top_(top),
      bitmap_(pdfium::MakeRetain<CFX_DIBitmap>()) {}

CFX_GlyphBitmap::CFX_GlyphBitmap(int left,
                                 int top,
                                 RetainPtr<CFX_DIBitmap> bitmap)
    : left_(left), top_(top), bitmap_(std::move(bitmap)) {}
```

Good:

```cpp
CFX_GlyphBitmap::CFX_GlyphBitmap(int left, int top)
    : CFX_GlyphBitmap(left, top, pdfium::MakeRetain<CFX_DIBitmap>()) {}

CFX_GlyphBitmap::CFX_GlyphBitmap(int left,
                                 int top,
                                 RetainPtr<CFX_DIBitmap> bitmap)
    : left_(left), top_(top), bitmap_(std::move(bitmap)) {}
```
