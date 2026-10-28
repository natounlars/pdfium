---
name: pdfium/use-defined-type-aliases-consistently
description: When declaring types in a scope or translation unit where a type alias is defined, use the alias consistently instead of spelling out fully qualified names
rubric: readability
severity: nit
---

**Rule.** When a type alias (such as `using Alias = Namespace::Class::Type;`) is
declared in a translation unit, class, or local scope, use the shortened alias
consistently across variable declarations, parameters, and return types within
that scope. Do not repeat the redundant fully qualified type name when a local
alias is defined.

**Why.** Spelling out redundant fully qualified type names when a local alias is
available clutters declarations, causes inconsistent type references, and
defeats the purpose of introducing the alias.

## Examples

Bad:

```cpp
using DecodedColorType = PngDecoderDelegate::DecodedColorType;

PngDecoderDelegate::DecodedColorType target_color =
    PngDecoderDelegate::DecodedColorType::kRgba;
```

Good:

```cpp
using DecodedColorType = PngDecoderDelegate::DecodedColorType;

DecodedColorType target_color = DecodedColorType::kRgba;
```
