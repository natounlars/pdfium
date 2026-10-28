---
name: pdfium/avoid-first-person-pronouns-in-comments
description: When writing or updating code comments, avoid first-person pronouns ('we', 'I', 'our', 'us') by phrasing objectively in imperative or third-person mood or naming concrete components
rubric: readability
severity: nit
---

**Rule.** In code comments and script documentation, avoid first-person pronouns
such as 'we', 'I', 'our', 'my', or 'us' (as well as colloquial contractions like
'we're', 'let's', or 'I'm'). Rephrase comments objectively using imperative mood
or third-person phrasing, or explicitly name the concrete class, function,
caller, or subsystem that performs the action or maintains the invariant.

**Why.** First-person pronouns in comments introduce conversational filler and
are ambiguous because readers cannot determine whether 'we' refers to the
current class, the caller, the runtime engine, or the original author. Writing
comments objectively or explicitly naming concrete entities clarifies ownership,
execution flow, and behavioral contracts, and prevents comments from becoming
stale or confusing across ownership changes.

## Examples

Bad:

```cpp
// When skip_font_enumeration_ is true (version 2), we rely on MapFont
// to handle font matching with the correct weight.

// Keep feeding more input into the decoder until we either get the image
// metadata, or we get a failure.

// In the normal "typing one character" case we only insert one undo item into the queue.
```

Good:

```cpp
// When `skip_font_enumeration_` is true (version 2), CFX_FontMapper
// relies on `MapFont()` to handle font matching with the correct weight.

// Keep feeding more input into the decoder until either the decoder fails
// or calls `PngReadHeader` to indicate `got_png_metadata_`.

// In the normal "typing one character" case, only one undo item goes into the queue.
```
