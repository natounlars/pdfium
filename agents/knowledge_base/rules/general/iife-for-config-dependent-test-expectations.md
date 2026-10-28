---
name: pdfium/iife-for-config-dependent-test-expectations
description: When setting test expectations across platform or renderer configurations, use an immediately invoked lambda with explicit checks instead of nested ternaries or fallbacks
rubric: readability
severity: should_fix
---

**Rule.** When defining test expectations (such as checksums, pixel digests, or
platform-specific strings) that vary by platform or runtime backend
configuration, initialize the expectation using an immediately invoked lambda
expression (`[]() { ... }()`). Place explicit runtime checks and `#if` build
flag guards inside the lambda with early returns for each supported
configuration, followed by a fallback return for the default case, rather than
chaining ternary operators or using separate variables across conditional
compilation blocks.

**Why.** Chaining ternary operators or defining multiple configuration-specific
constants with implicit fallbacks is brittle, hard to read, and obscures which
expectation belongs to which renderer or platform backend. An immediately
invoked lambda groups all configuration branches into a single expression, makes
each backend requirement explicit, and ensures changing backend assumptions
causes visible test failures rather than silently picking an unintended
fallback.

## Examples

Bad:

```cpp
#if defined(_SKIA_SUPPORT_)
const char kChecksumSkia[] = "df9fe67555b7ceb59c99036e8d2c1c76";
#else
const char kChecksumSkia[] = "9fe7eef8e51d15a604001854be6ed1ee";
#endif
#if BUILDFLAG(IS_APPLE)
const char kChecksumAgg[] = "2a308e8cc20a6221112c387d122075a8";
#else
const char kChecksumAgg[] = "9fe7eef8e51d15a604001854be6ed1ee";
#endif
const char* checksum = CFX_DefaultRenderDevice::SkiaIsDefaultRenderer()
                           ? kChecksumSkia
                           : kChecksumAgg;
```

Good:

```cpp
const char* checksum = []() {
#if defined(_SKIA_SUPPORT_)
  if (CFX_DefaultRenderDevice::SkiaIsDefaultRenderer()) {
    return "df9fe67555b7ceb59c99036e8d2c1c76";
  }
#endif
#if BUILDFLAG(IS_APPLE)
  if (!CFX_DefaultRenderDevice::SkiaPathsIsDefaultRenderer()) {
    return "2a308e8cc20a6221112c387d122075a8";
  }
#endif
  return "9fe7eef8e51d15a604001854be6ed1ee";
}();
```
