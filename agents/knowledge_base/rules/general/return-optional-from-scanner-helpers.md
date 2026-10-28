---
name: pdfium/return-optional-from-scanner-helpers
description: When implementing parsing, scanning, or skipping helpers that locate the next character or token, return std::optional<T> rather than a bool requiring buffer re-indexing
rubric: readability
severity: should_fix
---

**Rule.** When implementing parsing, scanning, or skipping helpers that locate
or advance to the next character, delimiter, or token, return std::optional<T>
(containing the found item, or std::nullopt on EOF or failure) rather than
returning a bool. Avoid requiring callers to perform buffer index arithmetic
(such as backtracking with pos - 1), re-read from the buffer, or pass separate
output parameters to retrieve the encountered element.

**Why.** Returning std::optional<T> communicates success/failure while directly
providing the reached element, avoiding error-prone backward buffer indexing,
duplicate buffer reads, and out-parameter boilerplate at call sites.

## Examples

Bad:

```cpp
// Bad: Helper returns bool, forcing caller to backtrack or re-index into buffer
bool CPDF_SimpleParser::SkipSpacesAndComments();

ByteStringView CPDF_SimpleParser::GetWord() {
  if (!SkipSpacesAndComments()) {
    return ByteStringView();
  }
  uint32_t start_position = cur_position_ - 1;
  uint8_t start_char = data_[start_position];
  // ...
}
```

Good:

```cpp
// Good: Helper returns std::optional<T> directly
std::optional<uint8_t> CPDF_SimpleParser::SkipSpacesAndComments();

ByteStringView CPDF_SimpleParser::GetWord() {
  std::optional<uint8_t> start_char = SkipSpacesAndComments();
  if (!start_char) {
    return ByteStringView();
  }
  // ...
}
```
