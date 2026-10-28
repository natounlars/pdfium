---
name: pdfium/core/no-defensive-empty-check-on-flate-encode
description: When calling in-memory stream compression helpers like FlateModule::Encode(), omit defensive empty-result checks or fallback branches assuming encoding failure
rubric: design
severity: should_fix
---

**Rule.** Do not add defensive fallback logic or .empty() result checks when
calling in-memory stream compression helpers (such as FlateModule::Encode()).
In-memory Flate compression is infallible and always returns a non-empty
container, so defer encoding until after filter preconditions and use the result
directly without error fallbacks.

**Why.** FlateModule::Encode() performs in-memory compression into a
pre-calculated destination buffer that cannot fail or return an empty container.
Defensive empty checks introduce unreachable dead code and unnecessarily hoist
compression before prerequisite filter checks.

## Examples

Bad:

```cpp
// Bad: Eagerly encoding and checking for empty result fallback
auto encoded_data = FlateModule::Encode(acc->GetSpan());
if (has_filter || !flate_encode || encoded_data.empty()) {
  data_ = acc->GetSpan();
  dict_ = stream->GetDict();
  return;
}
data_ = std::move(encoded_data);
```

Good:

```cpp
// Good: Bail out on filter preconditions first, then encode directly
if (has_filter || !flate_encode) {
  data_ = acc->GetSpan();
  dict_ = stream->GetDict();
  return;
}
data_ = FlateModule::Encode(acc->GetSpan());
```
