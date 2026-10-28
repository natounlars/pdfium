---
name: pdfium/core/grow-stream-decode-buffers-iteratively
description: When decoding or decompressing streams with dynamic output buffers, grow the buffer iteratively in a loop rather than recursively restarting the decoder
rubric: safety
severity: should_fix
---

**Rule.** When decompressing or decoding streams that require dynamic output
buffer growth (such as Brotli or Flate streams needing more output space),
expand the output container iteratively within a loop using `.resize()` and
resume decompression. Do not recursively invoke the decode function with a
larger estimated size from scratch.

**Why.** Recursively restarting decompression allocates multiple buffers across
call frames on the heap and reprocesses the input stream from the beginning,
leading to quadratic time complexity and excessive heap allocations instead of
resuming decompression in place.

## Examples

Bad:

```cpp
case BROTLI_DECODER_RESULT_NEEDS_MORE_OUTPUT:
  if (estimated_decode_size < kMaxDecodeSize) {
    uint32_t new_decode_size = std::min(
        estimated_decode_size * 2, static_cast<uint32_t>(kMaxDecodeSize));
    return Decode(src_span, params, new_decode_size);
  }
  return {DataVector<uint8_t>(), FX_INVALID_OFFSET};
```

Good:

```cpp
while (true) {
  auto output_span = pdfium::span(decoded_buffer).subspan(total_out);
  size_t available_out = output_span.size();
  uint8_t* next_out = output_span.data();
  BrotliDecoderResult result = BrotliDecoderDecompressStream(
      state.get(), &available_in, &next_in, &available_out, &next_out,
      &total_out);
  if (result == BROTLI_DECODER_RESULT_NEEDS_MORE_OUTPUT &&
      decoded_buffer.size() < kMaxDecodeBytes) {
    uint32_t new_decode_size =
        std::min(static_cast<uint32_t>(decoded_buffer.size()) * 2,
                 static_cast<uint32_t>(kMaxDecodeBytes));
    decoded_buffer.resize(new_decode_size);
  } else {
    // Process success or fatal failure...
    break;
  }
}
```
