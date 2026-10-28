---
name: pdfium/core/preserve-input-buffer-on-in-out-param-refactor-failure
description: When refactoring in-out buffer parameters to separate input and output parameters, verify error branches preserve and return original input buffers on failure
rubric: correctness
severity: should_fix
---

**Rule.** When refactoring fallible functions from in-out buffer parameters to
separate input and output parameters, verify error paths at all call sites. If
caller semantics require preserving the unmodified input data upon failure,
ensure error branches return or retain the original input buffer rather than
returning an unpopulated output buffer.

**Why.** In-out parameter functions implicitly preserve the original input
buffer when an operation fails. When splitting input and output buffers,
returning an unpopulated output container or null pointer on failure loses the
input data and causes regressions in callers expecting fallback data.

## Examples

Bad:

```cpp
bool ret = PNG_Predictor(Colors, BitsPerComponent, Columns,
                         pdfium::make_span(dest_buf.get(), dest_size),
                         &result_buf, &result_size);
// On failure, result_buf is null/empty, discarding the input data.
return {std::move(result_buf), result_size,
        ret ? bytes_consumed : FX_INVALID_OFFSET};
```

Good:

```cpp
bool ret = PNG_Predictor(Colors, BitsPerComponent, Columns,
                         pdfium::make_span(dest_buf.get(), dest_size),
                         &result_buf, &result_size);
if (!ret) {
  // Preserve and return the original input buffer on predictor failure.
  return {std::move(dest_buf), dest_size, FX_INVALID_OFFSET};
}
return {std::move(result_buf), result_size, bytes_consumed};
```
