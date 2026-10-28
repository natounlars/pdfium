---
name: pdfium/avoid-unordered-elements-are-for-single-element
description: When verifying single-element containers or membership in tests, use testing::Contains or ElementsAre instead of UnorderedElementsAre with one argument
rubric: readability
severity: should_fix
---

**Rule.** Do not use `testing::UnorderedElementsAre` with a single argument when
checking a container in tests. Use `testing::Contains` when asserting that a
container includes an element, or `testing::ElementsAre` when verifying a
container with exactly one element.

**Why.** `testing::UnorderedElementsAre` is intended for multi-element matching
where element order is ignored. For single-element checks, ordering is
meaningless; `testing::Contains` or `testing::ElementsAre` more clearly and
idiomatically expresses whether containment or exact single-element structure is
being asserted.

## Examples

Bad:

```cpp
// Bad: Using UnorderedElementsAre with a single matcher argument
EXPECT_THAT(overrides, testing::UnorderedElementsAre(
                           StreamSizeIsWithinRange(min_size, max_size)));
```

Good:

```cpp
// Good: Use Contains for element presence or ElementsAre for single-element container
EXPECT_THAT(overrides,
            testing::Contains(StreamSizeIsWithinRange(min_size, max_size)));
```
