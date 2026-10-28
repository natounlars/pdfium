---
name: pdfium/use-fxcrt-mask-for-enum-bitflags
description: Use singular `enum class` types, unqualified `Mask<E>`, variadic constructors, `.Clear()` to unset, `FromUnderlyingUnchecked` at API boundaries, and singular enums in single-flag helpers
rubric: readability
severity: should_fix
---

**Rule.** Name enum types representing individual flags or options using
singular nouns (e.g., `CharsetFlag`, `KeyFlag`, `StyleFlag`) rather than plural
nouns. When representing, passing, storing, or testing bitmask flags, define a
scoped enum (`enum class`) with atomic power-of-two values and use unqualified
`Mask<E>` (from `#include "core/fxcrt/mask.h"`). Do not use preprocessor
`#define` constants, multi-boolean structs, raw integer types (`int`,
`uint32_t`), manual `static_cast`, `fxcrt::to_underlying()`, or custom
`operator|` overloads for bit flag sets. Do not define composite bitmasks inside
the `enum class`; declare composite masks separately as `constexpr Mask<E>` (or
`inline constexpr Mask<E>` in headers) initialized with their constituent
enumerators. Initialize multi-flag or conditionally compiled masks using the
variadic `Mask<E>(flag1, flag2, ...)` constructor rather than bitwise-ORing
separate `Mask` temporaries. Use `Mask<E>::Clear(bits)` or zero-argument
`Mask<E>::Clear()` (or `->Clear()`) to unset specific flags or reset an
`fxcrt::Mask` instance to zero instead of bitwise negation with assignment
(`mask &= ~bits`, `mask = mask & ~bits`), assigning empty braces (`*mask = {}`,
`mask = {}`), or constructing a temporary default `Mask<E>()`. At raw integer
API boundaries, convert with `Mask<E>::FromUnderlyingUnchecked()` and
`.UncheckedValue()`. Conversely, for scalar or mutually exclusive enum values
where combination is impossible, or when defining single-flag query/mutator
methods (such as `HasFlag`, `RemoveFlag`, `AddFlag`, or `TestFlag`), accept and
store the singular enum type directly rather than `Mask<E>` to avoid
any-versus-all ambiguity; reserve `Mask<E>` parameters for operations that
explicitly manipulate composite bitmasks (such as `HasAllFlags` or `SetStyles`).

**Why.** `core/fxcrt/mask.h` provides type safety and overloaded bitwise
operators (`&`, `|`, `^`, `~`, `|=`, `&=`, `TestAll`, `Clear`) for scoped enum
flags and exports `Mask` into the global namespace. Singular enum type names
accurately reflect that each enumerator represents an individual option or bit
and pair cleanly with pluralized `Mask<E>` container variables. Keeping
enumerators strictly atomic ensures each enumerator represents a single distinct
flag without polluting the enum's value space. Variadic constructors fold over
all flags at compile time, eliminating redundant temporary `Mask` objects and
intermediate bitwise OR operations. Calling `.Clear(bits)` or `.Clear()`
directly expresses the intent to unset specific bits or clear all flags without
error-prone manual bitwise negation or redundant object construction. Accepting
singular enum parameters in single-flag helpers (`HasFlag`, `RemoveFlag`)
prevents any-versus-all ambiguity (`(flags & mask) != 0` vs `(flags & mask) ==
mask`), enforces that callers pass only individual atomic flags, and eliminates
unnecessary template indirection.

## Examples

Bad:

```cpp
// Anti-pattern 1: Plural enum names, macros, multi-bool structs, or composite enumerators in enum class:
enum class CharsetFlags : uint8_t {
  kNone = 0,
  kAnsi = 1 << 0,
  kSymbol = 1 << 1,
};
Mask<CharsetFlags> charsets_;

#define FPDFCREATE_INCREMENTAL (1 << 0)
struct CharsetFlagsStruct {
  bool ansi = false;
  bool symbol = false;
};
enum class WidgetStyle : uint32_t {
  kPopup = 1 << 0,
  kChild = 1 << 1,
  kWindowTypeMask = 3 << 0,  // Bad: composite bitmask inside enum definition
};

// Anti-pattern 2: Raw integers, to_underlying for bitwise logic, or ORing temporary Mask objects:
uint32_t mask = 0;
if (pWidget->GetStyleExts() & fxcrt::to_underlying(HighlightStyle::kInverted)) {
  mask |= fxcrt::to_underlying(HighlightStyle::kInverted);
}
constexpr Mask<RenderCapsFlag> kCaps =
    Mask<RenderCapsFlag>(RenderCapsFlag::kGetBits) |
    Mask<RenderCapsFlag>(RenderCapsFlag::kAlphaPath);

// Anti-pattern 3: Manual bitwise negation to unset flags or resetting via empty braces:
properties_.styles_ &= ~styles_removed;
flags = flags & ~kAllFlags;
*dwStyle = {};
mask = Mask<StyleFlag>();

// Anti-pattern 4: Mask<E> parameter for single-flag helpers or scalar enums:
bool HasFlag(Mask<StyleFlag> dwFlags) const {
  return (flags_ & dwFlags) != Mask<StyleFlag>();
}
void RemoveFlag(Mask<StyleFlag> dwFlags) {
  flags_.Clear(dwFlags);
}
bool IsEligible(Mask<CharsetFlag> flag);
```

Good:

```cpp
#include "core/fxcrt/mask.h"
#include "core/fxcrt/to_underlying.h"

// Singular enum class with atomic flags; declare composite masks separately:
enum class CharsetFlag : uint8_t {
  kNone = 0,
  kAnsi = 1 << 0,
  kSymbol = 1 << 1,
};
Mask<CharsetFlag> charsets_;

enum class WidgetStyle : uint32_t {
  kPopup = 1 << 0,
  kChild = 1 << 1,
};
inline constexpr Mask<WidgetStyle> kWidgetStyleWindowTypeMask = {
    WidgetStyle::kPopup, WidgetStyle::kChild};

// Use unqualified Mask<E>, variadic constructors, and FromUnderlyingUnchecked:
constexpr Mask<RenderCapsFlag> kCaps(RenderCapsFlag::kGetBits,
                                     RenderCapsFlag::kAlphaPath
#if defined(PDF_USE_SKIA)
                                     ,
                                     RenderCapsFlag::kShading
#endif
);
auto exts = Mask<HighlightStyle>::FromUnderlyingUnchecked(pWidget->GetStyleExts());
Mask<HighlightStyle> mask;
if (exts & HighlightStyle::kInverted) {
  mask |= HighlightStyle::kInverted;
}
pWidget->ModifyStyleExts(mask.UncheckedValue(), 0xFFFFFFFF);

// Use .Clear(bits) to unset flags and .Clear() to reset to zero:
properties_.styles_.Clear(styles_removed);
flags.Clear();
dwStyle->Clear();

// Accept singular enum types in single-flag helpers and scalar contexts:
bool HasFlag(StyleFlag flag) const {
  return (flags_ & flag) != Mask<StyleFlag>();
}
void RemoveFlag(StyleFlag flag) {
  flags_.Clear(flag);
}
bool IsEligible(CharsetFlag flag);
HighlightStyle highlight = HighlightStyle::kInverted;
pWidget->ModifyStyleExts(fxcrt::to_underlying(highlight), 0xFFFFFFFF);
```
