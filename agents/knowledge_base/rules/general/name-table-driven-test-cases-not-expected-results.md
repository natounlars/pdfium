---
name: pdfium/name-table-driven-test-cases-not-expected-results
description: When defining table-driven test case arrays containing input data, name the array kTestCases and loop variable test_case rather than kExpectedResults
rubric: readability
severity: should_fix
---

**Rule.** In table-driven tests where entries contain input parameters (such as
indices, flags, or arguments) alongside expected outputs, name the array
kTestCases (or kCases) and the loop variable test_case (or testcase). Reserve
kExpectedResults, kExpected*, and expected for data holding exclusively expected
output values.

**Why.** Naming a test data struct array kExpectedResults and iterating with
expected is misleading when struct fields represent inputs passed to the
function under test rather than expected outputs. Clear naming distinguishes
test case configurations from output fixtures.

## Examples

Bad:

```cpp
struct {
  int index;
  const char* name;
  size_t content_length;
  const char* content_checksum;
} kExpectedResults[]{...};

for (const auto& expected : kExpectedResults) {
  FPDF_GetXFAPacketName(document(), expected.index, ...);
}
```

Good:

```cpp
struct {
  int index;
  const char* name;
  size_t content_length;
  const char* content_checksum;
} kTestCases[]{...};

for (const auto& testcase : kTestCases) {
  FPDF_GetXFAPacketName(document(), testcase.index, ...);
}
```
