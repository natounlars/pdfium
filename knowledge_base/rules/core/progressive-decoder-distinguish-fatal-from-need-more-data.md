---
name: pdfium/core/progressive-decoder-distinguish-fatal-from-need-more-data
description: When implementing progressive decoder wrappers, distinguish fatal decode and creation errors from incomplete input, returning continue or retry status only on explicit need-more-data signals
rubric: correctness
severity: should_fix
---

**Rule.** When implementing or calling progressive decoder wrappers that can
suspend execution while awaiting additional input, distinguish fatal decode or
initialization errors from suspend/need-more-data conditions using explicit
status enums. Never return a continue/retry status (such as `kContinue`) on
general decoder creation failure or unrecoverable error; only return
continue/retry when the underlying parser explicitly reports incomplete input
(e.g. `kIncompleteInput` or `kNeedsMoreInput`).

**Why.** Collapsing fatal decoding or creation errors into continue/retry status
or generic boolean failure causes progressive decoding loops to mistake
unrecoverable stream corruption for an incomplete stream, triggering redundant
I/O, infinite read loops, or corrupted output instead of aborting immediately.

## Examples

Bad:

```cpp
// Bad: Conflating decoder creation failure or scanline error with needing more data.
decoder_ = SkBmpRustDecoder::Decode(std::move(stream), &result);
if (result == SkCodec::kIncompleteInput || !decoder_) {
  return Status::kContinue;
}

if (!decoder_context->ReadScanline(dest_buf.data())) {
  if (ReadMoreData(&status)) {
    continue;
  }
}
```

Good:

```cpp
// Good: Only return continue on explicit incomplete input; abort on fatal error.
decoder_ = SkBmpRustDecoder::Decode(std::move(stream), &result);
if (result == SkCodec::kIncompleteInput) {
  return Status::kContinue;
}
if (result != SkCodec::kSuccess || !decoder_) {
  return Status::kFail;
}

int err_code = decoder_context->ReadScanline(dest_buf.data());
if (err_code == DecoderContext::kFatal) {
  return FXCODEC_STATUS::kError;
}
if (err_code == DecoderContext::kNeedsMoreInput && ReadMoreData(&status)) {
  continue;
}
```
