---
name: pdfium/validate-enum-values-on-arithmetic-casts
description: When computing enum values via integer arithmetic and casting back using static_cast, explicitly validate that inputs or computed offsets correspond to valid enum constants
rubric: correctness
severity: should_fix
---

**Rule.** When computing enum values by offsetting integer values and casting
back using `static_cast<EnumType>`, explicitly validate that the source values
or computed results map to valid enumerators. Do not rely on loose heuristics
(such as modulo arithmetic) that may incorrectly accept non-applicable enum
members and generate invalid values.

**Why.** Integer arithmetic on enum values can easily produce values outside the
defined enumerator set. Loose arithmetic heuristics can match unintended enum
variants, and casting an out-of-range integer to an enum type can lead to
invalid program state and unexpected behavior downstream.

## Examples

Bad:

```cpp
CFX_StandardFont::Index AdjustBaseFontForStyle(
    CFX_StandardFont::Index base_font,
    uint32_t style) {
  // Relying on modulo arithmetic can accidentally match unrelated enum values.
  if (!style || (base_font % 4)) {
    return base_font;
  }
  int base_int = base_font;
  if (FontStyleIsForceBold(style) && FontStyleIsItalic(style)) {
    base_int += 2;
  } else if (FontStyleIsForceBold(style)) {
    base_int += 1;
  } else if (FontStyleIsItalic(style)) {
    base_int += 3;
  }
  return static_cast<CFX_StandardFont::Index>(base_int);
}
```

Good:

```cpp
bool IsStylableBaseFont(CFX_StandardFont::Index base_font) {
  return base_font == CFX_StandardFont::kCourier ||
         base_font == CFX_StandardFont::kHelvetica ||
         base_font == CFX_StandardFont::kTimes;
}

CFX_StandardFont::Index AdjustBaseFontForStyle(
    CFX_StandardFont::Index base_font,
    uint32_t style) {
  // Explicitly validate that base_font belongs to the stylable subset.
  if (!style || !IsStylableBaseFont(base_font)) {
    return base_font;
  }
  int base_int = base_font;
  if (FontStyleIsForceBold(style) && FontStyleIsItalic(style)) {
    base_int += 2;
  } else if (FontStyleIsForceBold(style)) {
    base_int += 1;
  } else if (FontStyleIsItalic(style)) {
    base_int += 3;
  }
  return static_cast<CFX_StandardFont::Index>(base_int);
}
```
