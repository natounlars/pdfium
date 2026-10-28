---
name: pdfium/avoid-temporal-words-in-comments
description: When writing code comments, avoid temporal phrasing like 'now', 'currently', or 'new' to describe behavior, and phrase descriptions timelessly.
rubric: readability
severity: nit
---

**Rule.** Do not use temporal phrasing like 'now', 'currently', 'new',
'recently', or 'previously' in code comments to describe current implementation
or steady-state behavior. Write comments timelessly to explain what the code
does, why it works, or what invariants hold so they remain clear and accurate
long after the CL lands.

**Why.** Temporal words are usually written to contrast a change against prior
behavior in a specific CL, but they quickly become confusing, misleading, or
stale to future readers who only see the steady-state code without historical
diff context.

## Examples

Bad:

```cpp
// `kAuto` now uses ICU UBA, which resolves to LTR because the first
// strong character is English.
```

Good:

```cpp
// `kAuto` uses the Unicode Bidirectional Algorithm, which resolves to LTR
// because the first strong character is English.
```
