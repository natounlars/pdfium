---
name: pdfium/core/preserve-decoder-state-and-context-cleanup-on-error
description: When handling decoder error or bailout paths, ensure internal status is set to error and context pointers are reset
rubric: correctness
severity: should_fix
---

**Rule.** When implementing or refactoring error handling and bailout paths in
decoder routines (such as replacing setjmp/longjmp with return codes), ensure
all associated state updates (such as setting status_ to FXCODEC_STATUS::kError)
and resource cleanups (such as resetting decoder context pointers) are
explicitly preserved. Do not return an error status code without resetting
active decoder contexts and updating internal state.

**Why.** Returning early from error branches without resetting the decoder
context and setting internal error status leaves decoder objects in an
inconsistent state, causing subsequent decode calls or callers to access stale,
unreset context pointers or miss that a fatal error occurred.

## Examples

Bad:

```cpp
if (err_code == LibjpegJpegContext::kFatal) {
  return FXCODEC_STATUS::kError;
}
```

Good:

```cpp
if (err_code == LibjpegJpegContext::kFatal) {
  context_.reset();
  status_ = FXCODEC_STATUS::kError;
  return FXCODEC_STATUS::kError;
}
```
