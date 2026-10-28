---
name: pdfium/avoid-duplicating-shared-test-expectations
description: When defining test expectation arrays or buffers sharing baseline data, define incremental delta constants and compose them instead of duplicating common prefix data
rubric: design
severity: should_fix
---

**Rule.** Do not duplicate common prefix or base data across multiple test
expectation arrays or buffers. Define incremental delta constants for additions
and compose or concatenate them dynamically in tests requiring the combined
data.

**Why.** Duplicating large arrays of test expectation data obscures what
specific incremental data is being verified in each test scenario, increases
boilerplate, and creates unnecessary maintenance overhead when the base
expectation changes.

## Examples

Bad:

```cpp
static constexpr std::array<FPDF_WCHAR, 39> kExpectedSingleTextAdded = {
    'H', 'e', 'l', 'l', 'o', ',', ' ', 'w', 'o', 'r', 'l', 'd', '!', '\r', '\n',
    0x8FD9, 0x662F, 0x7B2C, 0x2F00, 0x53E5, 0x3002, 0};
static constexpr std::array<FPDF_WCHAR, 53> kExpectedMultipleTextAdded = {
    // Duplicates entire kExpectedSingleTextAdded array plus suffix data:
    'H', 'e', 'l', 'l', 'o', ',', ' ', 'w', 'o', 'r', 'l', 'd', '!', '\r', '\n',
    0x8FD9, 0x662F, 0x7B2C, 0x2F00, 0x53E5, 0x3002, '\r', '\n',
    'H', 'e', 'l', 'l', 'o', ' ', 'a', 'g', 'a', 'i', 'n', '.', 0};
```

Good:

```cpp
static constexpr std::array<FPDF_WCHAR, 38> kExpectedSingleTextAdded = {
    'H', 'e', 'l', 'l', 'o', ',', ' ', 'w', 'o', 'r', 'l', 'd', '!', '\r', '\n',
    0x8FD9, 0x662F, 0x7B2C, 0x2F00, 0x53E5, 0x3002};
static constexpr std::array<FPDF_WCHAR, 14> kExpectedSecondTextAdded = {
    '\r', '\n', 'H', 'e', 'l', 'l', 'o', ' ', 'a', 'g', 'a', 'i', 'n', '.'};

// In test: compose combined expectation from delta constants.
std::vector<FPDF_WCHAR> expected_multiple_text_added;
expected_multiple_text_added.reserve(kExpectedSingleTextAdded.size() +
                                     kExpectedSecondTextAdded.size());
std::ranges::copy(kExpectedSingleTextAdded,
                  std::back_inserter(expected_multiple_text_added));
std::ranges::copy(kExpectedSecondTextAdded,
                  std::back_inserter(expected_multiple_text_added));
```
