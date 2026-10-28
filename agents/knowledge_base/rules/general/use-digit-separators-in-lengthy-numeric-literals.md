---
name: pdfium/use-digit-separators-in-lengthy-numeric-literals
description: When writing lengthy numeric literals such as large integer constants or timestamps, use single-quote digit separators to group digits for readability
rubric: readability
severity: nit
---

**Rule.** Use C++ single-quote digit separators (`'`) to group digits in lengthy
numeric literals (such as large integer constants, timestamps, byte counts, or
bitmasks). Group decimal digits into chunks of three and hexadecimal or binary
digits into chunks of two, four, or eight to make values easy to read and
verify.

**Why.** Long numeric literals without separators are prone to transcription
errors (such as missing or extra zeros) and are difficult to verify at a glance.
Single-quote digit separators improve code readability without affecting runtime
behavior or type semantics.

## Examples

Bad:

```cpp
// Hard to visually count digits or spot missing zeros
constexpr int64_t kTimestampMs = 1587654321000;
constexpr uint32_t kMask = 0xFF00FF00;
EXPECT_DOUBLE_EQ(1587654321000, result);
```

Good:

```cpp
// Digit separators make thousands and byte boundaries instantly recognizable
constexpr int64_t kTimestampMs = 1'587'654'321'000;
constexpr uint32_t kMask = 0xFF00'FF00;
EXPECT_DOUBLE_EQ(1'587'654'321'000, result);
```
