---
name: pdfium/avoid-proxy-null-checks-for-emptiness
description: When checking for empty elements, empty lines, or sentinel values, verify element emptiness directly instead of using helper object nullness as a proxy
rubric: correctness
severity: should_fix
---

**Rule.** Do not use helper or resolver object nullness as an indirect proxy for
an empty string, empty line, or sentinel value check. Inspect the element's
actual emptiness, index, or sentinel value directly before processing.

**Why.** A helper or resolver object may be null due to initialization or
backend failures rather than empty input, and individual elements can be empty
even when the helper is present. Relying on indirect proxy checks leads to
missed edge cases and incorrect control flow.

## Examples

Bad:

```cpp
// Using helper object nullness as an indirect proxy to skip empty lines:
if (!bidi_resolver) {
  fPosY -= line->line_info_.fLineDescent;
  continue;
}
```

Good:

```cpp
// Explicitly checking the line's start index for empty/sentinel line:
int32_t line_start = line->line_info_.nBeginWordIndex;
if (line_start < 0) {
  fPosY -= line->line_info_.fLineDescent;
  continue;
}
```
