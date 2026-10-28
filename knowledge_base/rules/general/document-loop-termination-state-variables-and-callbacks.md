---
name: pdfium/document-loop-termination-state-variables-and-callbacks
description: When commenting on loops or control flow whose termination depends on side effects, explicitly name the relevant state variables and callback methods
rubric: readability
severity: nit
---

**Rule.** When writing comments explaining loops, polling logic, or control flow
whose progress or termination depends on side effects (such as member variables
mutated by callbacks, delegates, or nested helper calls), explicitly name the
relevant state variables and callback methods in the comment. Connect the prose
explanation directly to the loop condition identifiers so readers understand how
the condition changes and terminates.

**Why.** When loop conditions check state variables modified indirectly by
nested calls or callbacks, high-level prose that omits those identifiers forces
readers to trace indirect call stacks to understand how the loop ever terminates
or makes progress. Explicitly citing the state variables and mutating callbacks
connects the comment to the code and clarifies the termination contract.

## Examples

Bad:

```cpp
// Keep feeding more input into the decoder until we either get the image
// metadata, or we get a failure.  (Note that `PngReadHeader` reports a
// failure when there is no `device_bitmap_` such as during image type
// detection.)
if (PngDecoder::ContinueDecode(png_context_.get(), codec_memory_)) {
  while (!got_png_metadata_ && PngReadMoreData(&status_)) {
  }
}
```

Good:

```cpp
// Keep feeding more input into the decoder until either the decoder 1) fails,
// or 2) calls `PngReadHeader` to indicate that it `got_png_metadata_`.
if (PngDecoder::ContinueDecode(png_context_.get(), codec_memory_)) {
  while (!got_png_metadata_ && PngReadMoreData(&status_)) {
  }
}
```
