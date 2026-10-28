---
name: pdfium/refer-to-local-variables-over-getters-in-comments
description: When writing implementation comments describing data passed to or processed by an operation, reference local variable names rather than stateful getter methods
rubric: readability
severity: nit
---

**Rule.** In explanatory implementation comments, refer to specific local
variable names rather than getter method names when describing data processed or
consumed by a function. Naming local variables prevents ambiguity when getter
return values change across sequential operations or state mutations.

**Why.** Getter methods can return different values or mutated states at
different points in a function (such as before versus after a buffer is consumed
or seeked). Referencing the specific local variable clearly identifies the exact
data snapshot being operated on.

## Examples

Bad:

```cpp
pdfium::span<uint8_t> src_buf = codec_memory->GetUnconsumedSpan();
ProcessData(src_buf);
// `libpng` always consumes all the data from `GetUnconsumedSpan`, so
// advance `codec_memory` to the end of the buffer.
codec_memory->Seek(codec_memory->GetSize());
```

Good:

```cpp
pdfium::span<uint8_t> src_buf = codec_memory->GetUnconsumedSpan();
ProcessData(src_buf);
// `libpng` always consumes all the data from `src_buf`, so
// advance `codec_memory` to the end of the buffer.
codec_memory->Seek(codec_memory->GetSize());
```
