---
name: pdfium/avoid-markdown-emphasis-in-comments
description: When writing code comments, avoid markdown-style formatting for emphasis (such as *word* or _word_); write comments in clean plain prose.
rubric: readability
severity: nit
---

**Rule.** Do not use markdown-style formatting (such as *word*, **word**, or
_word_) for emphasis in code comments. Write comments in clean, plain prose
without decorative or stylistic emphasis markers.

**Why.** Markdown emphasis asterisks or underscores in plain-text code comments
introduce visual noise without improving clarity or readability. Plain narrative
prose keeps code comments consistent and easy to scan.

## Examples

Bad:

```cpp
// In the legacy implementation, `CFX_BidiString` evaluates the overall
// direction *per physical line* rather than *per paragraph*.
// Note: This must be called *after* metadata is initialized.
```

Good:

```cpp
// In the legacy implementation, `CFX_BidiString` evaluates the overall
// direction per physical line rather than per paragraph.
// Note: This must be called after metadata is initialized.
```
