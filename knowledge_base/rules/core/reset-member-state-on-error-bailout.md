---
name: pdfium/core/reset-member-state-on-error-bailout
description: When returning early from stateful parsing or processing methods on error or allocation failure, explicitly reset modified member state to empty or uninitialized.
rubric: correctness
severity: should_fix
---

**Rule.** When handling error or failure bailouts (such as allocation failures
or invalid input) in stateful parser or processor methods, ensure all member
variables (such as spans, buffers, variants, or intermediate objects) are
explicitly reset to an empty or default-constructed state before returning. Do
not leave members holding partial or stale data that violates class invariants
or causes undefined behavior if the object is subsequently inspected or
destroyed.

**Why.** If an object encounters an error during a multi-stage process and exits
without clearing modified member state, callers or destructors that inspect
member fields (such as std::variant or pdfium::span) may read stale or invalid
data, leading to crashes, assertion failures, or logic errors.

## Examples

Bad:

```cpp
const size_t buffer_size = safe_size.ValueOrDie();
std::unique_ptr<uint8_t, FxFreeDeleter> buffer(
    FX_TryAlloc(uint8_t, buffer_size));
if (!buffer) {
  // Anti-pattern: leaves member in a stale or un-reset state.
  return Stage::kComplete;
}
```

Good:

```cpp
const size_t buffer_size = safe_size.ValueOrDie();
std::unique_ptr<uint8_t, FxFreeDeleter> buffer(
    FX_TryAlloc(uint8_t, buffer_size));
if (!buffer) {
  // Explicitly reset member state on early failure bailout.
  data_.emplace<pdfium::raw_span<const uint8_t>>();
  return Stage::kComplete;
}
```
