---
name: pdfium/avoid-redundant-empty-checks
description: When passing containers, strings, spans, or counts into helpers, decoders, or loops that naturally handle empty or zero input, omit redundant early returns
rubric: readability
severity: should_fix
---

**Rule.** Do not add redundant early returns or special-case guard clauses for
empty strings, spans, containers, or zero counts when the underlying helper,
decoder (e.g., CFX_UTF8Decoder), class constructor, or iteration loop naturally
handles empty or zero inputs and falls through to the same return value or
result. Allow the helper or loop to process empty inputs directly through the
regular execution path without pre-checks like IsEmpty(), empty(), or count ==
0.

**Why.** Explicit guard clauses for empty inputs or zero counts that are already
handled naturally by subsequent logic introduce redundant branching and code
clutter without providing functional or performance benefits. Standard loops and
decoders naturally execute zero times on empty inputs and produce the fallback
return value or empty result directly.

## Examples

Bad:

```cpp
// Redundant check before helper/decoder:
WideString FX_UTF8Decode(ByteStringView bsStr) {
  if (bsStr.IsEmpty())
    return WideString();

  CFX_UTF8Decoder decoder(bsStr);
  return decoder.TakeResult();
}

// Redundant check before loop:
if (count == 0) {
  return false;
}
for (int i = 0; i < count; i++) {
  if (SearchNode(glyph_span, name_buf, name_offset, child_offset, unicode)) {
    return true;
  }
}
return false;
```

Good:

```cpp
// Helper/decoder handles empty input naturally:
WideString FX_UTF8Decode(ByteStringView bsStr) {
  CFX_UTF8Decoder decoder(bsStr);
  return decoder.TakeResult();
}

// Loop naturally executes zero times and falls through:
for (int i = 0; i < count; i++) {
  if (SearchNode(glyph_span, name_buf, name_offset, child_offset, unicode)) {
    return true;
  }
}
return false;
```
