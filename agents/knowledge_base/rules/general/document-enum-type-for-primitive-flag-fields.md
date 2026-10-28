---
name: pdfium/document-enum-type-for-primitive-flag-fields
description: When declaring primitive integer struct members, variables, or functions holding enum bitflags or values, document the governing enum type in a comment
rubric: readability
severity: nit
---

**Rule.** When a primitive integer type (such as `uint32_t` or `int`) is used
for struct members, class fields, function parameters, or return types to store
values or bitmask combinations from an enum, add a comment documenting which
enum defines those values. Specify the governing enum type clearly so callers
and maintainers know the valid constants and bitflag definitions.

**Why.** Primitive integer types cannot enforce or communicate enum invariants
at compile time. Documenting the associated enum clarifies valid bitflags and
values, improving code readability and preventing invalid combinations or
mismatched constants.

## Examples

Bad:

```cpp
struct FontStyleInfo {
  uint32_t style;
  uint32_t os2_codepage_mask;
};

uint32_t GetFontStyle();
```

Good:

```cpp
struct FontStyleInfo {
  // `style` holds bitwise combinations of enum `FontStyle` values.
  uint32_t style;
  uint32_t os2_codepage_mask;
};

// Returns bitwise combinations of enum `FontStyle` values.
uint32_t GetFontStyle();
```
