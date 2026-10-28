---
name: pdfium/avoid-maybe-prefix-for-non-optional-variants
description: When naming non-optional variant type aliases or variables, avoid misleading 'Maybe' prefixes and use descriptive union names like FooOrBar instead
rubric: readability
severity: nit
---

**Rule.** Do not prefix variant type aliases or variable names with `Maybe`
(such as `MaybeFooOrBar` or `maybe_foo_or_bar`) when the variant is non-optional
and always holds one of its alternative types. Use direct union naming like
`FooOrBar`, reserving `Maybe` or `std::optional` for values that can be absent
or empty.

**Why.** A `Maybe` prefix implies optionality or absence (like `std::optional`
or variants with `std::monostate`). Using it on a non-optional variant is
misleading because the object is guaranteed to always hold one of its valid
alternative types.

## Examples

Bad:

```cpp
// Misleading 'Maybe' prefix implies the value might be empty or absent.
using MaybeBitmapOrCanvas = std::variant<CFX_DIBitmap*, SkCanvas*>;

void Draw(MaybeBitmapOrCanvas maybe_dest);
```

Good:

```cpp
// Descriptive union name accurately reflects that one alternative is always present.
using BitmapOrCanvas = std::variant<CFX_DIBitmap*, SkCanvas*>;

void Draw(BitmapOrCanvas dest);
```
