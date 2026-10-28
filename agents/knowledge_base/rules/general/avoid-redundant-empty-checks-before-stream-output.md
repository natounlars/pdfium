---
name: pdfium/avoid-redundant-empty-checks-before-stream-output
description: When appending strings or expression results to output streams, omit redundant non-empty or length checks and stream the expressions directly
rubric: readability
severity: nit
---

**Rule.** Do not guard stream insertion operations (`stream << ...`) with
redundant non-empty checks (such as `!str.IsEmpty()`, `str.GetLength() > 0`, or
`!str.empty()`) when writing an empty string is a safe no-op. Stream the
expression or function call result directly to eliminate unnecessary branches
and intermediate local variables.

**Why.** Streaming or appending an empty string or container to an output stream
or string builder is a safe no-op. Guarding stream operations with length or
emptiness checks introduces redundant conditional branches and forces temporary
local variables that clutter the code.

## Examples

Bad:

```cpp
const ByteString body = GenerateComboBoxAP(
    annot_dict, body_rect, text_color, font_size, provider);
if (body.GetLength() > 0) {
  app_stream << body;
}
```

Good:

```cpp
app_stream << GenerateComboBoxAP(
    annot_dict, body_rect, text_color, font_size, provider);
```
