---
name: pdfium/encapsulate-coupled-resource-lifetimes
description: When wrapping resources with coupled lifetimes, encapsulate dependencies inside the owning class—ordered before dependent members—instead of returning multi-part structs to callers
rubric: safety
severity: should_fix
---

**Rule.** Encapsulate dependent resources and backing buffers inside the owning
wrapper class rather than returning composite multi-part structs (such as paired
stream-and-handle structs) that force callers to manage coupled lifetimes. In
the wrapper class, declare prerequisite dependencies (like streams or backing
buffers) before dependent handles or records so C++ destructs them in reverse
declaration order, and document non-obvious lifetime requirements in member
comments.

**Why.** Returning composite structs with coupled handles leaks lifetime
management to callers and risks use-after-free bugs if a caller drops or moves
the underlying buffer before the dependent handle. Encapsulating all underlying
resources as private members of the wrapper class guarantees safe destruction
order and simplifies caller code.

## Examples

Bad:

```cpp
// Anti-pattern: caller must coordinate lifetime between stream and face.
struct FTStreamRecAndFace {
  std::unique_ptr<FXFT_StreamRec> ft_stream;  // Must outlive `face`.
  RetainPtr<CFX_Face> face;
};
static FTStreamRecAndFace OpenFromStream(...);
```

Good:

```cpp
class CFX_Face {
 private:
  // `font_stream_` must outlive `owned_stream_rec_`.
  RetainPtr<IFX_SeekableReadStream> font_stream_;
  // `owned_stream_rec_` must outlive `rec_`.
  std::unique_ptr<FXFT_StreamRec> owned_stream_rec_;
  ScopedFXFTFaceRec const rec_;
};

static RetainPtr<CFX_Face> OpenFromStream(...);
```
