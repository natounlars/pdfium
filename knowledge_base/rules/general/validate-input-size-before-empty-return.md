---
name: pdfium/validate-input-size-before-empty-return
description: When validating container or span input sizes against target collection state, check size compatibility before early-returning success on empty collections
rubric: correctness
severity: should_fix
---

**Rule.** When validating input spans or containers against target collection
size in fallible functions, verify size compatibility (e.g. `input.size() ==
target.size()`) before returning success early on empty collections. Do not
return early for empty target state before validating input sizes.

**Why.** Early-returning success when the target collection is empty before
validating the input size causes calls with non-empty input to silently succeed
as no-ops rather than failing validation, masking caller bugs.

## Examples

Bad:

```cpp
bool TextObject::SetCharPositions(pdfium::span<const float> positions) {
  // Bug: non-empty positions mistakenly returns true when char_codes_ is empty.
  if (char_codes_.empty()) {
    return true;
  }
  if (positions.size() != char_codes_.size()) {
    return false;
  }
  // ... apply positions ...
  return true;
}
```

Good:

```cpp
bool TextObject::SetCharPositions(pdfium::span<const float> positions) {
  // Check size match first so non-empty input is rejected when target is empty.
  if (positions.size() != char_codes_.size()) {
    return false;
  }
  if (char_codes_.empty()) {
    return true;
  }
  // ... apply positions ...
  return true;
}
```
