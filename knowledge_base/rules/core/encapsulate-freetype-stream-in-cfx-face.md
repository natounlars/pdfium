---
name: pdfium/core/encapsulate-freetype-stream-in-cfx-face
description: When managing fonts outside core/fxge/cfx_face, rely on CFX_Face for FreeType stream lifecycles instead of holding FXFT_StreamRec or including fx_freetype.h
rubric: design
severity: should_fix
---

**Rule.** In font managers, font descriptors, and font consumer classes outside
core/fxge/cfx_face, do not retain low-level FreeType structures (such as
FXFT_StreamRec or FT_Stream) or #include "core/fxge/freetype/fx_freetype.h".
Rely on CFX_Face to manage and encapsulate FreeType stream lifecycles and font
face handles internally.

**Why.** CFX_Face internally manages and owns the lifetime of underlying
FreeType stream and face structures. Retaining separate stream records in
higher-level font management classes creates redundant lifetime tracking, risks
dangling FreeType stream pointers, and violates the architectural encapsulation
of FreeType within core/fxge/cfx_face.

## Examples

Bad:

```cpp
#include "core/fxge/freetype/fx_freetype.h"

class CFGAS_FontDescriptor {
 public:
  RetainPtr<CFX_Face> GetFace() const { return face_; }

 private:
  std::unique_ptr<FXFT_StreamRec> ft_stream_;  // Manually keeping stream alive.
  RetainPtr<CFX_Face> face_;
};
```

Good:

```cpp
class CFGAS_FontDescriptor {
 public:
  RetainPtr<CFX_Face> GetFace() const { return face_; }

 private:
  RetainPtr<CFX_Face> face_;  // CFX_Face manages stream lifetime internally.
};
```
