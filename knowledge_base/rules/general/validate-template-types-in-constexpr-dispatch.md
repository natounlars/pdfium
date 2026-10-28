---
name: pdfium/validate-template-types-in-constexpr-dispatch
description: When using if constexpr to dispatch on template types among a closed set, validate the fallback branch with static_assert instead of silently defaulting
rubric: correctness
severity: should_fix
---

**Rule.** When using `if constexpr` to dispatch on template type parameters
among a closed set of supported types, explicitly validate the remaining allowed
type(s) using `static_assert` in the fallback or `else` branch. Do not silently
default or leave unhandled template type branches unverified.

**Why.** Silently defaulting to a specific type in template type dispatch allows
unsupported or unexpected types to compile successfully with incorrect runtime
behavior (such as wrong pixel format or memory layout). Explicit compile-time
assertions ensure that any unsupported type parameter fails at compile time.

## Examples

Bad:

```cpp
SkColorType dest_color_type = kBGRA_8888_SkColorType;
if constexpr (std::is_same_v<DestPixelStruct, FX_RGBA_STRUCT<uint8_t>>) {
  dest_color_type = kRGBA_8888_SkColorType;
}
```

Good:

```cpp
SkColorType dest_color_type;
if constexpr (std::is_same_v<DestPixelStruct, FX_BGRA_STRUCT<uint8_t>>) {
  dest_color_type = kBGRA_8888_SkColorType;
} else {
  static_assert(std::is_same_v<DestPixelStruct, FX_RGBA_STRUCT<uint8_t>>);
  dest_color_type = kRGBA_8888_SkColorType;
}
```
