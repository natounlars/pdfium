---
name: pdfium/initialize-status-out-parameters-to-error
description: When declaring a status or result out-parameter variable for a fallible function, initialize it to an error or invalid state rather than success
rubric: readability
severity: should_fix
---

**Rule.** When declaring a status, error, or result variable before passing its
address or reference as an out-parameter to a parsing, decoding, or fallible
function, initialize it to an error or invalid state (such as kInvalidInput,
kError, or kFailure) rather than a success state (such as kSuccess or kOk).

**Why.** Initializing a status out-parameter to success is overly optimistic. If
the callee fails early or encounters an unhandled bailout path without assigning
to the out-parameter, subsequent checks may falsely treat the operation as
successful or misinterpret the failure state.

## Examples

Bad:

```cpp
SkCodec::Result result = SkCodec::kSuccess;
decoder_ = SkBmpRustDecoder::Decode(std::move(stream), &result);
if (!decoder_) {
  return ConvertCodecResult(result);
}
```

Good:

```cpp
SkCodec::Result result = SkCodec::kInvalidInput;
decoder_ = SkBmpRustDecoder::Decode(std::move(stream), &result);
if (!decoder_) {
  return ConvertCodecResult(result);
}
```
