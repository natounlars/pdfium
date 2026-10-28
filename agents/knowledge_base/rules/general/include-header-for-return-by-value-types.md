---
name: pdfium/include-header-for-return-by-value-types
description: 'When declaring functions or methods returning a struct or class by value in headers, #include the type''s defining header instead of forward-declaring it'
rubric: readability
severity: blocking
---

**Rule.** When declaring a function or method in a header file that returns a
struct or class by value, #include the header defining that return type rather
than relying solely on a forward declaration (e.g., `struct Foo;` or `class
Foo;`). Ensure the declaring header is self-contained so callers invoking the
function have the complete type definition available.

**Why.** While C++ allows declaring a function signature returning an incomplete
type with only a forward declaration, any caller invoking the function requires
the complete type definition to construct, copy, move, or destroy the returned
value. Forward-declaring the return type leaves the header incomplete for
callers, forcing them to manually include prerequisite headers and risking
compilation failures.

## Examples

Bad:

```cpp
// In header file:
namespace fxcodec {
struct DataAndBytesConsumed;
}

class FlateModule {
 public:
  static fxcodec::DataAndBytesConsumed FlateOrLZWDecode(
      pdfium::span<const uint8_t> src_span,
      size_t estimated_size);
};

fxcodec::DataAndBytesConsumed GlobalDecode(
    pdfium::span<const uint8_t> src_span);
```

Good:

```cpp
// In header file:
#include "core/fxcodec/data_and_bytes_consumed.h"

class FlateModule {
 public:
  static fxcodec::DataAndBytesConsumed FlateOrLZWDecode(
      pdfium::span<const uint8_t> src_span,
      size_t estimated_size);
};

fxcodec::DataAndBytesConsumed GlobalDecode(
    pdfium::span<const uint8_t> src_span);
```
