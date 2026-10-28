---
name: pdfium/avoid-hardcoded-loop-bounds-in-test-helpers
description: When iterating over container elements in test assertion helpers, use dynamic size accessors for loop bounds and assert size preconditions instead of hard-coding fixed integer limits
rubric: readability
severity: nit
---

**Rule.** In test assertion helper functions and loops that iterate over
elements in a container, span, or array, use dynamic size accessors (such as
container.size() - 1 or span.size()) for loop bounds rather than hard-coding
fixed integer limits. Verify container size invariants or non-emptiness (e.g.
ASSERT_GT(container.size(), 0) or ASSERT_EQ(expected.size(), container.size()))
before or during iteration.

**Why.** Hard-coding fixed integer bounds and sizes in test helpers makes test
logic brittle, tightly couples assertion iteration to a single test input size,
and prevents reusing the helper across test cases with varying data lengths.

## Examples

Bad:

```cpp
// Hard-coding fixed size and loop bounds in test helper:
ASSERT_EQ(9, section.GetWordArraySize());
for (int i = 0; i < 8; ++i) {
  EXPECT_LT(section.GetWordFromArray(i)->fWordX,
            section.GetWordFromArray(i + 1)->fWordX);
}
```

Good:

```cpp
// Dynamically bounding loop by container size accessor:
ASSERT_GT(section.GetWordArraySize(), 0);
for (size_t i = 0; i < section.GetWordArraySize() - 1; ++i) {
  EXPECT_LT(section.GetWordFromArray(i)->fWordX,
            section.GetWordFromArray(i + 1)->fWordX);
}
```
