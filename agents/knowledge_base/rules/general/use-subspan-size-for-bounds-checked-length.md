---
name: pdfium/use-subspan-size-for-bounds-checked-length
description: When calculating remaining buffer length or consumed bytes from a span, use span.subspan(offset).size() instead of manual subtraction like span.size() - offset
rubric: safety
severity: should_fix
---

**Rule.** When computing the remaining or consumed length of a buffer from a
span and an offset, use `span.subspan(offset).size()` (or `size_bytes()`) rather
than manual subtraction such as `span.size() - offset`. Single-argument
`subspan(offset)` asserts that `offset <= size` internally, providing automatic
bounds checking against underflow and invalid offsets.

**Why.** Manual subtraction `span.size() - offset` can underflow or produce
unexpected values if `offset > span.size()`, unless guarded by separate explicit
assertions. Calling `span.subspan(offset).size()` delegates offset validation to
the span's internal runtime bounds assertion, preventing integer underflow and
ensuring safety without extra boilerplate.

## Examples

Bad:

```cpp
// Bad: Manual subtraction risks underflow if available_in > src_span.size().
return {std::move(decoded_buffer),
        static_cast<uint32_t>(src_span.size() - available_in)};
```

Good:

```cpp
// Good: subspan() internally asserts offset <= size, preventing underflow.
return {std::move(decoded_buffer),
        static_cast<uint32_t>(src_span.subspan(available_in).size())};
```
