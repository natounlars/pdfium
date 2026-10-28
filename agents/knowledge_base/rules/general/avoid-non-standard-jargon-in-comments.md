---
name: pdfium/avoid-non-standard-jargon-in-comments
description: When writing code or test comments, use plain, standard terminology rather than author-specific jargon or non-standard shorthand that requires CL context
rubric: readability
severity: nit
---

**Rule.** Write code and test comments using clear, standard language and
established domain terms rather than non-standard shorthand or author-specific
jargon. Ensure explanations are self-contained and easily understood by future
readers without requiring historical CL or diff context.

**Why.** Idiosyncratic shorthand or coined terms confuse future maintainers who
lack the author's internal mental model or review thread context. Plain,
descriptive phrasing ensures comments remain unambiguous and maintainable over
time.

## Examples

Bad:

```cpp
// The RTL run [w4, sp4, w5] (indices 6, 7, 8) is macro-reversed.
```

Good:

```cpp
// The RTL run [w4, sp4, w5] (indices 6, 7, 8) has its words ordered from
// right to left.
```
