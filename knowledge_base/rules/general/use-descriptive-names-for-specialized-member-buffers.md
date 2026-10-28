---
name: pdfium/use-descriptive-names-for-specialized-member-buffers
description: When declaring member buffers or auxiliary fields for specialized edge cases or fallback processing, use descriptive names reflecting their specific role rather than generic identifiers
rubric: readability
severity: nit
---

**Rule.** Give specialized, secondary, or fallback member buffers and auxiliary
data fields descriptive names that clearly communicate their specific role and
lifecycle (such as `src_remainder_buf_` or `fallback_line_buf_`). Avoid overly
generic identifiers (such as `src_buf_` or `buf_`) that can be mistaken for
primary or general-purpose data containers.

**Why.** Generic buffer names like `src_buf_` mislead maintainers by implying
general-purpose or primary buffer usage when the field is only allocated or
populated for specialized edge cases alongside existing buffers (such as
`line_buf_` or `mask_buf_`). Descriptive identifiers clarify object state, data
lifetimes, and separation of concerns.

## Examples

Bad:

```cpp
class CPDF_DIB {
  // ...
  mutable DataVector<uint8_t> line_buf_;
  mutable DataVector<uint8_t> mask_buf_;
  // Misleading: used only for holding remaining truncated stream data.
  mutable DataVector<uint8_t> src_buf_;
};
```

Good:

```cpp
class CPDF_DIB {
  // ...
  mutable DataVector<uint8_t> line_buf_;
  mutable DataVector<uint8_t> mask_buf_;
  // Clear: descriptive name specifies the edge-case role.
  mutable DataVector<uint8_t> src_remainder_buf_;
};
```
