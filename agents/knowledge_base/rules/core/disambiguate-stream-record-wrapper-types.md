---
name: pdfium/core/disambiguate-stream-record-wrapper-types
description: When defining helper structs or variables holding low-level stream records alongside abstract stream interfaces, include StreamRec in the name to avoid ambiguity
rubric: readability
severity: nit
---

**Rule.** When declaring structs, helper types, or variables that wrap concrete
FreeType stream records (such as FXFT_StreamRec) in scopes where abstract stream
interfaces (like IFX_SeekableReadStream) are present, name the type or variable
with 'StreamRec' rather than generic 'Stream'. Keep the naming distinct so
readers can tell record wrappers apart from abstract stream parameters.

**Why.** In font loading subsystems, functions often accept abstract stream
interfaces such as IFX_SeekableReadStream. Using generic 'Stream' for low-level
C record wrapper structs or variables creates ambiguity about whether an
abstraction or a raw FreeType record is being referenced or held.

## Examples

Bad:

```cpp
struct FTStreamAndFace {
  std::unique_ptr<FXFT_StreamRec> ft_stream;
  RetainPtr<CFX_Face> face;
};

FTStreamAndFace LoadFace(const RetainPtr<IFX_SeekableReadStream>& font_stream,
                         int32_t iFaceIndex);
```

Good:

```cpp
struct FTStreamRecAndFace {
  std::unique_ptr<FXFT_StreamRec> ft_stream;
  RetainPtr<CFX_Face> face;
};

FTStreamRecAndFace LoadFace(
    const RetainPtr<IFX_SeekableReadStream>& font_stream,
    int32_t iFaceIndex);
```
