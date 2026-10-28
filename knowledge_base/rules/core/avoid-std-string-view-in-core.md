---
name: pdfium/core/avoid-std-string-view-in-core
description: When declaring string views or porting utility types in core PDFium code, use ByteStringView or WideStringView instead of std::string_view or <string_view>
rubric: readability
severity: should_fix
---

**Rule.** In core PDFium code and utility headers, do not `#include
<string_view>`, use `std::string_view`, or provide `std::string_view` conversion
helpers. Use PDFium's string view classes (`ByteStringView` and
`WideStringView`, or `pdfium::span` for raw buffers) instead.

**Why.** PDFium standardizes on `ByteStringView` and `WideStringView` across its
core modules rather than standard library string views. Avoiding
`std::string_view` in production classes prevents unnecessary header
dependencies and maintains consistency with PDFium's string type hierarchy.

## Examples

Bad:

```cpp
#include <string_view>

#include "core/fxcrt/span.h"

constexpr auto as_string_view(pdfium::span<const char> s) {
  return std::string_view(s.begin(), s.end());
}
```

Good:

```cpp
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/span.h"

// In core PDFium code, use ByteStringView or WideStringView instead of std::string_view.
constexpr ByteStringView as_bytestringview(pdfium::span<const char> s) {
  return ByteStringView(s);
}
```
