---
name: pdfium/use-enum-class-for-states-and-modes
description: When representing discrete states, modes, options, formats, or multi-step lifecycles, use scoped enum class instead of raw integers or coordinated boolean flags
rubric: design
severity: should_fix
---

**Rule.** Define and use strongly typed scoped enumerations (`enum class`)
rather than raw integer types/magic constants (`int`, `uint32_t`) or multiple
coordinated boolean flags/parameters/structs when representing discrete states,
operating modes, options, formats, error/status codes, or multi-step execution
lifecycles. Name enumerators in `kCamelCase` (e.g., `kNone`, `kOption`) and
specify an explicit underlying type (such as `uint8_t`) when storage size
matters.

**Why.** Raw integers lack type safety, permit invalid or swapped arguments at
call sites, and disable switch exhaustiveness checks. Conversely, multiple
boolean flags for mutually exclusive options permit invalid combinations (such
as multiple flags set simultaneously) and increase state complexity. Scoped
`enum class` types make invalid states unrepresentable, self-document function
signatures, and enable compiler diagnostics.

## Examples

Bad:

```cpp
// Bad: raw integer parameters or members for discrete modes and formats.
const CFX_GlyphBitmap* LoadGlyphBitmap(uint32_t glyph_index,
                                       int anti_alias,
                                       int dest_format);
int trans_method_ = -1;

// Bad: multiple coordinated boolean flags/parameters for mutually exclusive options.
struct WSTRModifiers {
  bool force_ansi = false;
  bool force_unicode = false;
  bool force_int64 = false;
};
void Format(bool force_ansi, bool force_unicode, bool force_int64);
```

Good:

```cpp
// Good: scoped enum class for discrete modes and format options.
enum class FontAntiAliasingMode { kNone, kAntiAlias };
const CFX_GlyphBitmap* LoadGlyphBitmap(uint32_t glyph_index,
                                       FontAntiAliasingMode anti_alias,
                                       FormatType dest_format);

enum class TransformMethod : uint8_t {
  kInvalid,
  k8BppGrayToRgbMaybeAlpha,
  k8BppRgbToRgbNoAlpha,
};
TransformMethod trans_method_ = TransformMethod::kInvalid;

// Good: scoped enum class for mutually exclusive modifiers and states.
enum class WSTRModifier {
  kNone,
  kForceAnsi,
  kForceUnicode,
  kForceInt64,
};
void Format(WSTRModifier modifier);
```
