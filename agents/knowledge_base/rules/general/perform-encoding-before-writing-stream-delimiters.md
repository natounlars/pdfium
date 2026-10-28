---
name: pdfium/perform-encoding-before-writing-stream-delimiters
description: When serializing formatted data to streams or buffers, perform encoding or conversion computations before emitting opening delimiters and payload tokens
rubric: readability
severity: nit
---

**Rule.** In serialization and formatting functions, perform data encoding,
conversions, and size validation before writing opening delimiters or content to
the output stream. Keep stream insertion operations grouped together rather than
interleaving preparation logic between delimiter writes.

**Why.** Grouping data conversions and validations prior to stream emission
prevents partial or premature delimiter writes before data is ready, and keeps
the stream serialization sequence clean and readable.

## Examples

Bad:

```cpp
char ans[8];
*pBuffer << "<";
size_t numChars = FXSYS_ToUTF16BE(unicode, ans);
CHECK_LE(numChars, std::size(ans));
for (size_t i = 0; i < numChars; ++i) {
  *pBuffer << ans[i];
}
*pBuffer << ">";
```

Good:

```cpp
char ans[8];
size_t numChars = FXSYS_ToUTF16BE(unicode, ans);
CHECK_LE(numChars, std::size(ans));
*pBuffer << "<";
auto ans_span = pdfium::make_span(ans).first(numChars);
for (char c : ans_span) {
  *pBuffer << c;
}
*pBuffer << ">";
```
