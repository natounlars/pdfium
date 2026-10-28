---
name: pdfium/cast-container-size-to-int-in-test-assertions
description: When comparing an unsigned container size against a signed integer return value in test assertions, cast the container size to int
rubric: readability
severity: should_fix
---

**Rule.** In test assertions (such as EXPECT_EQ or ASSERT_EQ) comparing an
unsigned container's .size() (size_t) against a signed integer return value
(int), cast the container size to int via static_cast<int>(container.size())
rather than casting the signed return value to size_t.

**Why.** Locally constructed test containers are known to be small and safely
fit in an int. Conversely, casting a signed return value to size_t converts
negative error return values (such as -1) into SIZE_MAX, which can produce
confusing diagnostic messages or mask assertion failures in relational
comparisons.

## Examples

Bad:

```cpp
// Bad: Casting the signed return value to size_t converts negative values to SIZE_MAX.
ASSERT_EQ(expected_visual_order.size(),
          static_cast<size_t>(section.GetWordArraySize()));
```

Good:

```cpp
// Good: Casting the known-small test container size to int preserves signed diagnostics.
ASSERT_EQ(static_cast<int>(expected_visual_order.size()),
          section.GetWordArraySize());
```
