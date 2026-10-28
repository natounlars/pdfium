---
name: pdfium/core/standard-stream-decoder-decompression-limit
description: When defining maximum uncompressed stream or image decoding size limits to prevent memory bombs, use the standard 1 GiB threshold rather than overly low caps
rubric: correctness
severity: should_fix
---

**Rule.** When establishing maximum uncompressed output limits for stream,
image, or font decoders to protect against memory exhaustion, standardize on the
1 GiB threshold (1024 * 1024 * 1024 bytes) consistent with other fxcodec
decoders. Do not set overly restrictive caps (such as 64 MB) that reject valid,
large PDF data streams.

**Why.** Arbitrarily low decompression caps cause legitimate large PDF streams
and high-resolution images to fail to decode and render. A 1 GiB ceiling
protects against pathological decompression bombs while preserving compatibility
with valid PDF content.

## Examples

Bad:

```cpp
// Overly restrictive limit rejects valid large PDF streams:
constexpr size_t kMaxDecodeBytes = 64 * 1024 * 1024;  // 64 MiB
```

Good:

```cpp
// Standard 1 GiB ceiling consistent with other fxcodec decoders:
constexpr size_t kMaxDecodeBytes = 1024 * 1024 * 1024;  // 1 GiB
```
