---
name: pdfium/avoid-redundant-zero-initialization-of-defaulted-structs
description: When working with default-initialized variables or structs with in-class initializers (e.g. std::optional, FX_*_STRUCT), omit redundant fallback assignments (e.g. std::nullopt, {0, ...}, or {}) in unhandled branches
rubric: readability
severity: should_fix
---

**Rule.** Do not add redundant fallback assignments or reset branches (such as
`var = std::nullopt;`, `struct_var = {0, ...};`, `reset_bgra = set_bgra = {0, 0,
0, 0};`, or `var = {};`) for local variables and struct or class instances whose
declarations already provide default initialization or in-class member
initializers (such as `std::optional<T>` or `FX_*_STRUCT` types). Rely on
default construction to establish the default or empty initial value, and omit
unnecessary `else` branches or reset statements.

**Why.** Default-constructed `std::optional` instances and structs with in-class
member initializers already guarantee proper default or empty initial values
(e.g., zeros or `std::nullopt`). Explicitly reassigning default or zero values
(`{0, 0, 0, 0}`, `std::nullopt`, or `{}`) in unhandled or fallback branches
creates unnecessary boilerplate, clutters control flow, and obscures branch
logic without altering program semantics.

## Examples

Bad:

```cpp
// Redundant zero-initialization of defaulted struct in else/reset branches:
FX_BGRA_STRUCT<uint8_t> reset_bgra;
FX_BGRA_STRUCT<uint8_t> set_bgra;
if (pBitmap->IsMaskFormat()) {
  reset_bgra = set_bgra = {0, 0, 0, 0};
} else {
  reset_bgra = ArgbToBGRAStruct(pBitmap->GetPaletteArgb(0));
  set_bgra = ArgbToBGRAStruct(pBitmap->GetPaletteArgb(1));
}

// Redundant std::nullopt reassignment to default-initialized optional:
std::optional<CFX_StandardFont::Index> base_font;
if (std_font.has_value() && std_font.value() < CFX_StandardFont::kSymbol) {
  base_font = std_font.value();
} else {
  base_font = std::nullopt;
}
```

Good:

```cpp
// Rely on default construction for struct initial values:
FX_BGRA_STRUCT<uint8_t> reset_bgra;
FX_BGRA_STRUCT<uint8_t> set_bgra;
if (!pBitmap->IsMaskFormat()) {
  reset_bgra = ArgbToBGRAStruct(pBitmap->GetPaletteArgb(0));
  set_bgra = ArgbToBGRAStruct(pBitmap->GetPaletteArgb(1));
}

// Rely on std::optional default initialization to std::nullopt:
std::optional<CFX_StandardFont::Index> base_font;
if (std_font.has_value() && std_font.value() < CFX_StandardFont::kSymbol) {
  base_font = std_font.value();
}
```
