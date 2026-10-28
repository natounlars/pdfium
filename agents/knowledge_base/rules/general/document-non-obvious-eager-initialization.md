---
name: pdfium/document-non-obvious-eager-initialization
description: When performing eager initialization or constructing decoders in progressive or multi-stage routines, add an explanatory comment detailing why execution proceeds immediately rather than deferring
rubric: readability
severity: nit
---

**Rule.** When performing eager initialization, constructing underlying decoders
or parsers, or setting up multi-stage processing state before all data is
available, add an explanatory comment explaining why the step executes
immediately rather than deferring or returning early. Document the invariant
(such as having buffered sufficient header bytes) so readers understand the
control flow and precondition requirements.

**Why.** In progressive and streaming decoders or multi-stage parsers,
initializing an underlying decoder or internal state early rather than waiting
for subsequent chunks or returning early can look counter-intuitive or
premature. An explanatory comment clarifies the precondition invariants and
prevents maintainers from misinterpreting eager initialization as a control-flow
bug.

## Examples

Bad:

```cpp
// Non-obvious eager initialization without explanatory comment.
if (!decoder_) {
  ClampBmpHeaderOffset(
      codec_memory_->GetBufferSpan().first<kMinHeaderBytes>(), span.size());
  codec_memory_->Seek(0);
  auto stream = std::make_unique<CodecMemorySkStream>(codec_memory_);
  decoder_ = SkBmpRustDecoder::Decode(std::move(stream), &result);
}
```

Good:

```cpp
// There are enough bytes to construct and initialize a decoder,
// if not already created by a previous call.
if (!decoder_) {
  ClampBmpHeaderOffset(
      codec_memory_->GetBufferSpan().first<kMinHeaderBytes>(), span.size());
  codec_memory_->Seek(0);
  auto stream = std::make_unique<CodecMemorySkStream>(codec_memory_);
  decoder_ = SkBmpRustDecoder::Decode(std::move(stream), &result);
}
```
