---
name: pdfium/use-scoped-trace-for-repeated-assertion-messages
description: When multiple test assertions inside loops or blocks share diagnostic context, use SCOPED_TRACE() instead of streaming repetitive failure messages to each assertion
rubric: readability
severity: nit
---

**Rule.** In GoogleTest test loops or code blocks containing multiple assertions
that share diagnostic context (such as an iteration index or item name), use
SCOPED_TRACE() once for the enclosing scope instead of streaming redundant
failure messages to each individual EXPECT_* or ASSERT_* call. Construct the
trace with SCOPED_TRACE(testing::Message() << ...) or a descriptive string.

**Why.** Streaming identical diagnostic context via operator<< across every
assertion in a loop adds redundant boilerplate and visual clutter.
SCOPED_TRACE() automatically attaches contextual information to all assertion
failures occurring within the current scope and cleans up cleanly upon scope
exit.

## Examples

Bad:

```cpp
for (int i = 0; i < char_count; ++i) {
  EXPECT_LE(loose_rect.left, char_left) << "Character " << i;
  EXPECT_GE(loose_rect.right, char_right) << "Character " << i;
}
```

Good:

```cpp
for (int i = 0; i < char_count; ++i) {
  SCOPED_TRACE(testing::Message() << "Character " << i);
  EXPECT_LE(loose_rect.left, char_left);
  EXPECT_GE(loose_rect.right, char_right);
}
```
