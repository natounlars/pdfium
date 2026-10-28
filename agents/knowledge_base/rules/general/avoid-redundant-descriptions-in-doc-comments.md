---
name: pdfium/avoid-redundant-descriptions-in-doc-comments
description: When writing class or interface doc comments, describe their purpose and intended use case rather than enumerating specific callers, implementers, or redundant file descriptions
rubric: readability
severity: nit
---

**Rule.** When documenting classes or interfaces, describe their purpose,
capabilities, and intended use cases rather than enumerating specific callers,
subclasses, or implementers. Avoid redundant filler phrases (such as repeating
what a referenced file or type is based on), and focus doc comments on the
abstraction's contract and usage since callers and implementers can be
discovered via code search and change over time.

**Why.** Listing specific callers or implementers in class comments provides
little technical value and quickly becomes stale as the codebase evolves.
Documenting the class's purpose and usage model clarifies its abstraction
contract, while omitting redundant file descriptions keeps comments concise and
maintainable.

## Examples

Bad:

```cpp
// Abstract interface used by `bmp_decoder.h` and `skia_bmp_decoder.h`.
class BmpDecoderDelegate {
  // ...
};

// Abstract interface used by the `libpng`-based decoder from
// `libpng_png_decoder.h` and from `skia_png_decoder.cpp`.
class PngDecoderDelegate {
  // ...
};
```

Good:

```cpp
// Delegate interface for progressive decoding of BMP scanlines and input buffers.
class BmpDecoderDelegate {
  // ...
};

// Delegate interface for streaming decoded PNG scanline and palette data.
class PngDecoderDelegate {
  // ...
};
```
