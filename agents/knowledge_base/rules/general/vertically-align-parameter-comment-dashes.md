---
name: pdfium/vertically-align-parameter-comment-dashes
description: When formatting multi-line parameter lists in function comments using dash separators, vertically align the dashes by space-padding parameter names.
rubric: readability
severity: nit
---

**Rule.** When documenting function parameters in comments using the hyphen/dash
separator style (`<param> - <desc>`), pad parameter names with spaces so that
all hyphens (`-`) and their descriptions are vertically aligned across the list.
Do not place hyphens immediately after variable-length parameter names without
alignment padding.

**Why.** Vertically aligning dashes and description text establishes a clean
tabular structure that makes parameter names and descriptions easy to scan
across multi-line function documentation comments.

## Examples

Bad:

```cpp
// `source` -       The format must be `FXDIB_Format::k1bppRgb` and it must
//                  have a palette.
// `palette_span` - The size must be `CFX_DIBBase::kPaletteSize` to be able
//                  to hold the new palette.
```

Good:

```cpp
//   source       - The format must be `FXDIB_Format::k1bppRgb` and it must
//                  have a palette.
//   palette_span - The size must be `CFX_DIBBase::kPaletteSize` to be able
//                  to hold the new palette.
```
