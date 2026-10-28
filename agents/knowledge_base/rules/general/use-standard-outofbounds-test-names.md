---
name: pdfium/use-standard-outofbounds-test-names
description: When writing unit test cases exercising out-of-bounds or boundary conditions, use standard OutOfBounds naming (such as OutOfBoundsRead) rather than ad-hoc phrasing like ReadOverBoundary
rubric: readability
severity: nit
---

**Rule.** When writing unit test cases that exercise out-of-bounds access or
boundary failures (such as invalid offsets, buffer lengths, or indices), name
the test case using standard OutOfBounds terminology (e.g., OutOfBounds,
OutOfBoundsRead, OutOfBoundsWrite) rather than idiosyncratic phrasing like
ReadOverBoundary or ReadPastEnd.

**Why.** Standardizing out-of-bounds test case names around established idioms
(such as OutOfBounds or OutOfBoundsRead) improves test suite consistency and
makes test failure modes and boundary coverage easily searchable and
recognizable across test suites.

## Examples

Bad:

```cpp
TEST(CFX_ReadOnlyVectorStreamTest, ReadOverBoundary) {
  DataVector<uint8_t> data = {'a', 'b', 'c'};
  auto stream = pdfium::MakeRetain<CFX_ReadOnlyVectorStream>(std::move(data));

  uint8_t buffer[2];
  EXPECT_FALSE(stream->ReadBlockAtOffset(buffer, 2));
}
```

Good:

```cpp
TEST(CFX_ReadOnlyContainerStreamTest, OutOfBoundsRead) {
  DataVector<uint8_t> data = {'a', 'b', 'c'};
  auto stream =
      pdfium::MakeRetain<CFX_ReadOnlyDataVectorStream>(std::move(data));

  uint8_t buffer[2];
  EXPECT_FALSE(stream->ReadBlockAtOffset(buffer, 2));
}
```
