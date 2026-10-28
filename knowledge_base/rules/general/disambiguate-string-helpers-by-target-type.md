---
name: pdfium/disambiguate-string-helpers-by-target-type
description: Include the target string type or encoding in helper function names when converting or appending to ByteString vs. WideString instead of overloading.
rubric: readability
severity: nit
---

**Rule.** When defining helper functions that encode, convert, or append text,
characters, or code points to distinct string or buffer types (such as
`ByteString` vs. `WideString`), include the target type or encoding in the
function name (e.g., `AppendCodePointToByteString` and
`AppendCodePointToWideString`). Do not rely on function overloads differentiated
only by container or encoding reference parameters.

**Why.** Overloading generic helper names across `ByteString` (8-bit bytes /
UTF-8) and `WideString` (16-bit wide characters) makes call sites ambiguous and
obscures the underlying character encoding and target buffer type. Explicitly
naming the destination type makes call sites self-documenting, avoids accidental
overload resolution mismatches, and clarifies encoding semantics without
requiring readers to inspect argument types.

## Examples

Bad:

```cpp
// Generic overloaded helper names obscure destination type and encoding semantics.
void AppendCodePoint(char32_t code_point, ByteString& buffer);
void AppendCodePoint(char32_t code_point, WideString& buffer);

AppendCodePoint(code_point, my_byte_string);
AppendCodePoint(code_point, my_wide_string);
```

Good:

```cpp
// Explicit helper names specify destination type and encoding.
void AppendCodePointToByteString(char32_t code_point, ByteString& buffer);
void AppendCodePointToWideString(char32_t code_point, WideString& buffer);

AppendCodePointToByteString(code_point, my_byte_string);
AppendCodePointToWideString(code_point, my_wide_string);
```
