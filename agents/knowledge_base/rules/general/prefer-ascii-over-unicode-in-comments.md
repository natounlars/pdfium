---
name: pdfium/prefer-ascii-over-unicode-in-comments
description: When writing comments in source files, prefer standard ASCII characters and punctuation such as double dashes (--) over Unicode punctuation like em-dashes (—)
rubric: readability
severity: nit
---

**Rule.** In code comments and source files, prefer standard ASCII characters
and punctuation over Unicode punctuation (such as using double hyphens `--`
instead of em-dashes `—` or en-dashes `–`, straight quotes `"`/`'` instead of
curly quotes `“”`/`‘’`, and three periods `...` instead of ellipsis `…`). Keep
source comments purely in ASCII unless non-ASCII characters are specifically
necessary to explain localized or external encoding behavior.

**Why.** Standard ASCII punctuation renders consistently across all terminal
environments, text editors, code review tools, and patch workflows without
encoding discrepancies or accidental character corruption.

## Examples

Bad:

```cpp
// Don't trust /Count — it may not match the actual number of valid kids.
// Use “default” fallback — see spec.
```

Good:

```cpp
// Don't trust /Count -- it may not match the actual number of valid kids.
// Use "default" fallback -- see spec.
```
