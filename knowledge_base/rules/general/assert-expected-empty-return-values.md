---
name: pdfium/assert-expected-empty-return-values
description: When calling a function whose return value is expected to be empty under caller preconditions, assert that invariant with CHECK or DCHECK instead of discarding the result
rubric: readability
severity: nit
---

**Rule.** When calling a function whose return value is expected to be empty or
unpopulated under the caller's preconditions, capture the return value and
explicitly assert that invariant using CHECK() or DCHECK() rather than silently
discarding it.

**Why.** Silently discarding return values that callers assume to be empty
conceals contract violations and allows unexpected state or data corruption to
propagate unnoticed. Capturing and asserting the return value verifies
programmer expectations in runtime builds and documents caller preconditions.

## Examples

Bad:

```cpp
// Bad: Silently discarding the return value conceals unexpected non-empty results.
ConvertBuffer(dest_format, dest_buf, pitch, width, height, source, src_left,
              src_top);
```

Good:

```cpp
// Good: Capture and verify that the returned palette is empty under these preconditions.
DataVector<uint32_t> dest_palette =
    ConvertBuffer(dest_format, dest_buf, pitch, width, height, source, src_left,
                  src_top);
CHECK(dest_palette.empty());
```
