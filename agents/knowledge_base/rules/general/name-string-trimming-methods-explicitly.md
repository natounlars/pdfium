---
name: pdfium/name-string-trimming-methods-explicitly
description: When defining or naming string-trimming methods, specify the processed character class explicitly (such as TrimWhitespace) rather than using vague descriptors like TrimUsual.
rubric: readability
severity: nit
---

**Rule.** Name string-trimming and character-stripping helper methods and member
functions explicitly after the character class or behavior being processed
(e.g., TrimWhitespace(), TrimWhitespaceFront(), TrimWhitespaceBack()). Do not
use ambiguous or vague descriptors like TrimUsual(), TrimNormal(), or
TrimDefault().

**Why.** Vague method names like TrimUsual() do not communicate which characters
are being stripped (such as whitespace, null bytes, or control characters) and
force readers to inspect implementation details. Explicit names like
TrimWhitespace() make the character set self-documenting at call sites and align
with Chromium string utility conventions.

## Examples

Bad:

```cpp
// Vague descriptors obscure which characters are being trimmed.
void TrimUsual();
void TrimUsualFront();
void TrimUsualBack();
```

Good:

```cpp
// Explicit names clearly identify the character class being stripped.
void TrimWhitespace();
void TrimWhitespaceFront();
void TrimWhitespaceBack();
```
