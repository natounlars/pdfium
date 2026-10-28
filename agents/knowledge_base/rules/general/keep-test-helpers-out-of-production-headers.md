---
name: pdfium/keep-test-helpers-out-of-production-headers
description: When declaring test-only helpers, formatters, or stream operator<< overloads, place them in test files or test support headers rather than production headers
rubric: design
severity: should_fix
---

**Rule.** Do not declare or expose helper functions, test utilities, data
extractors, printer formatters (such as PrintTo), or stream operator<< overloads
in production headers or source files when they are only used by tests. Keep
test-only helpers local to test files (such as in an anonymous namespace in a
*_unittest.cpp file) or declare and define them in dedicated test support
headers (such as *_test_support.h) and testonly targets.

**Why.** Exposing test-only helpers and formatting overloads in production
headers pollutes public API surfaces, obscures production interfaces, increases
binary size, and risks creating dangling declarations whose definitions only
exist in test binaries. Placing test helpers in test files or dedicated testonly
test support headers enforces clean architectural separation between production
code and test infrastructure.

## Examples

Bad:

```cpp
// In production header core/fxge/fx_font.h:
// Test helper exposed in production header solely for unit tests:
pdfium::span<const uint8_t> GetFontTable(pdfium::span<const uint8_t> font_data,
                                         uint32_t tag,
                                         size_t face_offset);

// In production header core/fxcrt/fx_coordinates.h:
// Stream formatter declared for tests, defined in test_support target:
std::ostream& operator<<(std::ostream& os, const CFX_FloatRect& rect);
```

Good:

```cpp
// In test file core/fxge/fx_font_unittest.cpp:
namespace {
pdfium::span<const uint8_t> GetFontTable(pdfium::span<const uint8_t> font_data,
                                         uint32_t tag,
                                         size_t face_offset) {
  return ...;
}
}  // namespace

// In test support header core/fxcrt/fx_coordinates_test_support.h:
class CFX_FloatRect;
std::ostream& operator<<(std::ostream& os, const CFX_FloatRect& rect);
```
