---
name: pdfium/clarify-empty-loop-body-comments
description: When commenting deliberately empty loop bodies, use unambiguous phrasing like 'No for-loop body' or 'Deliberately empty body' instead of 'No for body'
rubric: readability
severity: nit
---

**Rule.** When documenting a deliberately empty loop body (such as for, while,
or do-while), use unambiguous phrasing such as '// No for-loop body.' or '//
Deliberately empty body.' rather than phrasing like '// No for body.' where C++
keywords can be misread as English prepositions.

**Why.** Keywords like 'for' double as common English prepositions, making
phrasing like 'No for body' confusing or ambiguous to parse. Explicitly writing
'for-loop' or 'Deliberately empty body' clarifies author intent for readers.

## Examples

Bad:

```cpp
for (++i; i < n && s[i] != 0x001B; ++i) {
  // No for body. The loop searches for the terminating 0x001B.
}
```

Good:

```cpp
for (++i; i < n && s[i] != 0x001B; ++i) {
  // No for-loop body. The loop searches for the terminating 0x001B.
}
```
