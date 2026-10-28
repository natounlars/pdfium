---
name: pdfium/preserve-destination-offset-in-span-copy
description: When refactoring memcpy or memmove to span utilities like fxcrt::spancpy, ensure destination offsets are preserved using .subspan(offset) instead of unsliced spans
rubric: correctness
severity: should_fix
---

**Rule.** When replacing raw pointer copying operations (such as
memcpy(&dest[offset], ...) or memmove(dest + offset, ...)) with span copy
functions like fxcrt::spancpy, fxcrt::spanmove, fxcrt::try_spancpy, or
fxcrt::try_spanmove, preserve destination offsets by applying .subspan(offset)
to the destination span. Passing the full unsliced span copies data to index 0
rather than the intended target offset.

**Why.** Passing an un-offset destination span to span copy functions causes
copied data to overwrite the beginning of the buffer instead of writing at the
specified offset, corrupting buffer contents and leading to subtle data
corruption bugs.

## Examples

Bad:

```cpp
// Offset from raw memcpy(&dest[offset], src, size) was lost during refactoring:
fxcrt::spancpy(pdfium::make_span(m_data),
               pdfium::make_span(static_cast<const uint8_t*>(buffer), size));
```

Good:

```cpp
// Slice destination span using .subspan(offset) to preserve the target write position:
fxcrt::spancpy(pdfium::make_span(m_data).subspan(offset),
               pdfium::make_span(static_cast<const uint8_t*>(buffer), size));
```
