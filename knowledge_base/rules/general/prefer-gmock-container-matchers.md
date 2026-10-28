---
name: pdfium/prefer-gmock-container-matchers
description: When asserting container contents or element properties in tests, use GMock container matchers with EXPECT_THAT instead of manual loops, size checks, indexing, or std::all_of
rubric: readability
severity: should_fix
---

**Rule.** In unit and embedder tests, prefer GoogleTest/GMock container matchers
(such as `ElementsAre`, `ElementsAreArray`, `UnorderedElementsAre`,
`UnorderedElementsAreArray`, `testing::Each`, `testing::Pointwise`, or
`testing::ContainerEq`) paired with `EXPECT_THAT` to verify container contents.
Avoid manual container `.size()` assertions followed by index-based checks
(`container[0]`), manual `for` loops that assert expectations
element-by-element, or `EXPECT_TRUE(std::all_of(...))` predicates.

**Why.** GMock container matchers express test intent concisely and
declaratively in a single expectation. When a failure occurs, GMock generates
detailed, actionable failure diagnostics pinpointing mismatched indices, failing
elements, and actual vs. expected values, avoiding repetitive indexing
boilerplate or opaque boolean failure messages from `std::all_of`.

## Examples

Bad:

```cpp
// Bad: Manual size check and index assertions
ASSERT_EQ(2u, runs.size());
EXPECT_EQ(0, runs[0].start);
EXPECT_EQ(3, runs[1].start);

// Bad: Manual loop or std::all_of for element-wise checks
for (unsigned short b : buffer) {
  EXPECT_EQ(0u, b);
}
EXPECT_TRUE(std::all_of(buffer.begin(), buffer.end(),
                        [](auto c) { return c == 0; }));
```

Good:

```cpp
// Good: GMock matchers verify size and values with rich failure diffs
EXPECT_THAT(runs, ElementsAre(ResolvedRun{0}, ResolvedRun{3}));

// Good: testing::Each verifies all elements concisely
EXPECT_THAT(buffer, testing::Each(0u));
```
