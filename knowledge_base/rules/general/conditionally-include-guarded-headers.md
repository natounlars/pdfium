---
name: pdfium/conditionally-include-guarded-headers
description: 'When including headers used solely within conditionally compiled code or opt-in sub-features, guard #include directives under specific matching preprocessor flags rather than unconditionally or broadly'
rubric: readability
severity: should_fix
---

**Rule.** When symbols or declarations from an included header are used
exclusively within conditionally compiled code blocks (such as sanitizers,
platform checks, or opt-in debug/feature flags), wrap the `#include` directive
in the specific matching preprocessor condition (such as `#if
defined(ADDRESS_SANITIZER)` or `#if defined(PDF_ENABLE_SKIA_TYPEFACE_CHECKS)`).
Do not include such headers unconditionally at the top of the file or under
overly broad outer build configuration macros (such as `#if
defined(PDF_USE_SKIA)`) when the sub-feature or check is inactive.

**Why.** Unconditionally including headers or placing them under overly broad
configuration flags forces unnecessary header parsing across unrelated builds,
bloats compilation dependencies, and risks compilation failures or header
pollution in configurations where the specific feature, sanitizer, or debug
check is inactive.

## Examples

Bad:

```cpp
// Bad: Header needed only for sanitizer check is included unconditionally.
#include <cstddef>
#include <cstdint>

inline void ProbeForLifetimeIssue() {
#if defined(ADDRESS_SANITIZER)
  if (m_pObj) {
    reinterpret_cast<const volatile uint8_t*>(m_pObj)[0];
  }
#endif
}

// Bad: Headers needed only for debug checks are included under broad backend flag.
#if defined(PDF_USE_SKIA)
#include "third_party/skia/include/core/SkFont.h"
#include "third_party/skia/include/core/SkTypeface.h"

// #define PDF_ENABLE_SKIA_TYPEFACE_CHECKS 1
#endif
```

Good:

```cpp
// Good: Header is conditionally included under matching sanitizer guard.
#include <cstddef>

#if defined(ADDRESS_SANITIZER)
#include <cstdint>
#endif

inline void ProbeForLifetimeIssue() {
#if defined(ADDRESS_SANITIZER)
  if (m_pObj) {
    reinterpret_cast<const volatile uint8_t*>(m_pObj)[0];
  }
#endif
}

// Good: Headers are guarded under specific feature flag that references them.
#if defined(PDF_USE_SKIA)
// #define PDF_ENABLE_SKIA_TYPEFACE_CHECKS 1
#endif

#if defined(PDF_ENABLE_SKIA_TYPEFACE_CHECKS)
#include "third_party/skia/include/core/SkFont.h"
#include "third_party/skia/include/core/SkTypeface.h"
#endif
```
