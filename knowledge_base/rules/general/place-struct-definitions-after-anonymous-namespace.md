---
name: pdfium/place-struct-definitions-after-anonymous-namespace
description: When defining non-anonymous structs or helper classes in source files, place them after the anonymous namespace rather than among includes
rubric: readability
severity: nit
---

**Rule.** Do not define helper structs or classes within the `#include` section
of a source file. Consolidate all `#include` directives at the top of the
translation unit, and place definitions of non-anonymous structs (such as
forward-declared helper types) after the anonymous namespace and before member
method implementations.

**Why.** Placing struct or class definitions among `#include` directives breaks
header consolidation and clutters the top of the translation unit. Structs
forward-declared at namespace or global scope in headers cannot be defined
inside an anonymous namespace without altering their linkage and type identity,
so placing their full definitions between the anonymous namespace and class
method implementations maintains a clean, predictable file structure.

## Examples

Bad:

```cpp
#include "core/fpdfapi/parser/cpdf_document.h"

#if defined(PDF_ENABLE_FONTATIONS)
#include "core/fxge/skrifa/src/main.rs.h"
#include "third_party/rust/cxx/v1/cxx.h"
struct SkrifaFontHolder {
  explicit SkrifaFontHolder(rust::Box<skrifa::PsFont> f) : font(std::move(f)) {}
  rust::Box<skrifa::PsFont> font;
};
#endif

namespace {
// ...
}  // namespace
```

Good:

```cpp
#include "core/fpdfapi/parser/cpdf_document.h"

#if defined(PDF_ENABLE_FONTATIONS)
#include "core/fxge/skrifa/src/main.rs.h"
#include "third_party/rust/cxx/v1/cxx.h"
#endif

namespace {
// ...
}  // namespace

#if defined(PDF_ENABLE_FONTATIONS)
struct SkrifaFontHolder {
  explicit SkrifaFontHolder(rust::Box<skrifa::PsFont> f) : font(std::move(f)) {}
  rust::Box<skrifa::PsFont> font;
};
#endif
```
