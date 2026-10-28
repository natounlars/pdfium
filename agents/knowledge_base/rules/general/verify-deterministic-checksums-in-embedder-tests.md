---
name: pdfium/verify-deterministic-checksums-in-embedder-tests
description: When verifying rendered or saved document output in embedder tests using VerifySavedDocument or CompareBitmap, assert against deterministic checksums instead of passing nullptr
rubric: testing
severity: should_fix
---

**Rule.** In embedder and unit tests that verify rendered or saved document
output (such as VerifySavedDocument() or CompareBitmap()), verify against
expected checksums or expectation filenames instead of passing nullptr when the
output is deterministic. When output rendering differs between graphics
backends, branch on CFX_DefaultRenderDevice::UseSkiaRenderer() to supply the
backend-specific expected checksums.

**Why.** Passing nullptr or omitting checksum comparisons in test verification
helpers skips output validation entirely, allowing rendering regressions,
serialization corruptions, and unwanted visual artifacts to go unnoticed even
though the operation produces deterministic output.

## Examples

Bad:

```cpp
// Bad: skips checksum verification by passing nullptr despite deterministic output.
VerifySavedDocument(612, 792, /*md5=*/nullptr);
```

Good:

```cpp
// Good: verifies against deterministic checksums for each supported renderer.
const char* last_checksum = []() {
  if (CFX_DefaultRenderDevice::UseSkiaRenderer()) {
    return "423b20c18c177e78c93d8b67594e49f1";
  }
  return "111c38e9bf9e2ba0a57b875cca596fff";
}();
VerifySavedDocument(612, 792, last_checksum);
```
