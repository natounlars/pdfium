---
name: pdfium/colocate-comments-with-described-logic
description: Place explanatory comments directly adjacent to the operations they justify rather than before early exits or trailing returns, and before entire blocks rather than on isolated case labels
rubric: readability
severity: should_fix
---

**Rule.** Place explanatory comments directly adjacent to the specific
statements, expressions, or allocations they justify (such as private
constructor rationales or algorithm steps) rather than grouping them before
early exits or placing them on trailing return statements. Conversely, when
documenting caveats, preconditions, or behavior that applies across an entire
block, conditional statement, or switch statement, place the explanatory comment
before the construct rather than annotating an individual case label or branch.

**Why.** Placing comments at the wrong control-flow scope misleads readers about
which operations or code paths are actually governed by the rationale. Comments
placed before early exits imply that bypassed paths execute the described logic;
trailing return comments detach rationales from the allocations they justify;
and case-label comments incorrectly suggest a construct-wide invariant is unique
to a single branch.

## Examples

Bad:

```cpp
// Clamp coordinates. Smaller absolute value will be recalculated.
CFX_PointF new_pos = HardClip(curr_pos);
if (curr_pos == new_pos) {
  return new_pos;
}

auto result = pdfium::WrapRetain(new CFX_Face(stream, face_rec));
return result;  // Private ctor.

if (pdfium::IsPlatformShortcutKey(flags)) {
  switch (key_code) {
    case pdfium::VKEY_A:
    case pdfium::VKEY_Z:  // Also covers {Ctrl,Cmd}+Shift+Z.
      return false;
    default:
      break;
  }
}
```

Good:

```cpp
// Clamp current position.
CFX_PointF new_pos = HardClip(curr_pos);
if (curr_pos == new_pos) {
  return new_pos;
}
// Smaller absolute value will be recalculated.

// Private ctor.
auto result = pdfium::WrapRetain(new CFX_Face(stream, face_rec));
return result;

// Note: Shift state is intentionally not filtered here, covering all modifier combinations.
if (pdfium::IsPlatformShortcutKey(flags)) {
  switch (key_code) {
    case pdfium::VKEY_A:
    case pdfium::VKEY_Z:
      return false;
    default:
      break;
  }
}
```
