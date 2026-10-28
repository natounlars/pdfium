---
name: pdfium/core/document-buffer-cursor-flush
description: When performing non-obvious buffer cursor operations to flush cached data (such as Seek(GetSize())), add an explanatory comment detailing why the cursor is moved
rubric: readability
severity: should_fix
---

**Rule.** When performing non-obvious buffer or stream cursor operations—such as
seeking a buffered reader (e.g. `CFX_CodecMemory`) to its end
(`Seek(GetSize())`) to flush or discard stale unconsumed data before restarting
reading at offset 0—add an explanatory comment detailing why the cursor is moved
to the end.

**Why.** In buffered readers such as `CFX_CodecMemory`, unconsumed bytes are
computed as the span from the current cursor position to the buffer size.
Calling `Seek(GetSize())` empties the unconsumed span, effectively discarding
cached data so subsequent reads fetch fresh data from the underlying source
file. Without an explanatory comment, seeking to the end right when resetting
file offsets appears counter-intuitive or buggy to readers.

## Examples

Bad:

```cpp
// Restart reading from the start of the file.
offset_ = 0;
codec_memory_->Seek(codec_memory_->GetSize());
```

Good:

```cpp
// Discard old/stale data from `codec_memory_` and restart reading the `file_`
// from `offset_` 0.
codec_memory_->Seek(codec_memory_->GetSize());
offset_ = 0;
```
