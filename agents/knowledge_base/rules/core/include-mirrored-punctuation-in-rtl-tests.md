---
name: pdfium/core/include-mirrored-punctuation-in-rtl-tests
description: When testing RTL or bidirectional text extraction and marked content (/ActualText) handling, include test cases for paired mirrored punctuation and directional runs spanning marked content boundaries
rubric: testing
severity: should_fix
---

**Rule.** When adding or modifying unit or embedder tests for bidirectional or
right-to-left (RTL) text extraction and marked content (`/ActualText`), include
test cases that exercise both: (1) paired or mirrored punctuation characters
(such as `()`, `[]`, `{}`) to verify that character mirroring via
`GetMirrorChar()` is correctly applied or suppressed; and (2) directional runs
that span across marked content boundaries (such as literal RTL text adjacent to
RTL `/ActualText`) rather than aligning with them, ensuring segmenters do not
assume segment and marked content boundaries coincide.

**Why.** Directional segmenters partition text runs by character directionality
independently of marked content spans, and visual reordering swaps mirrored
punctuation characters. Testing only aligned alphanumeric segments misses
regressions where mirroring is applied inappropriately or where character
attributes are only inspected at run boundaries.

## Examples

Bad:

```cpp
// Bad: Only tests alphanumeric RTL text wholly contained within /ActualText,
// omitting mirrored punctuation and runs crossing marked content boundaries:
static const wchar_t kExpectedText[] = {0x05de, 0x05d9, 0x05dd, '\0'};
EXPECT_EQ(kExpectedText, buffer);
```

Good:

```cpp
// Good: Tests paired punctuation mirroring and bidi runs spanning across
// marked content boundaries (e.g. literal RTL text adjacent to /ActualText):
// םולש (/ActualText) followed by literal text בן and mirrored brackets:
static const wchar_t kExpectedText[] = {
    0x05dd, 0x05d5, 0x05dc, 0x05e9, ' ', 0x05d1, 0x05df, ' ', '[', ']', '\0'};
EXPECT_EQ(kExpectedText, buffer);
```
