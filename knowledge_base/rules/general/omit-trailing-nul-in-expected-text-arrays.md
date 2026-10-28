---
name: pdfium/omit-trailing-nul-in-expected-text-arrays
description: When verifying NUL-terminated text extraction or string APIs in tests, omit trailing NUL from expected character arrays and assert termination separately
rubric: readability
severity: nit
---

**Rule.** In unit and embedder tests verifying NUL-terminated text or string
APIs (such as FPDFText_GetText), omit trailing NUL terminators from expected
character arrays, string constants, and span parameters. Compare the text
content against the non-terminated expected span (e.g. using
pdfium::span(actual_buffer).first(expected_size) with ElementsAreArray()), and
separately assert that the output buffer's final element is NUL (EXPECT_EQ(0,
actual_buffer.back())).

**Why.** Omitting trailing NUL terminators simplifies composing and
concatenating expected character constants across test cases, prevents integer
underflow or off-by-one errors when calculating character counts with size() -
1, and separates verifying text payload from verifying buffer termination.

## Examples

Bad:

```cpp
// Bad: Expected character array includes NUL terminator.
static constexpr std::array<FPDF_WCHAR, 6> kExpectedText = {'H', 'e', 'l', 'l', 'o', 0};

void TestExtractedText(pdfium::span<const FPDF_WCHAR> expected) {
  int actual_count = FPDFText_CountChars(text_page.get());
  ASSERT_EQ(static_cast<int>(expected.size() - 1), actual_count);

  std::vector<FPDF_WCHAR> actual_buffer(actual_count + 1);
  ASSERT_EQ(actual_count + 1,
            FPDFText_GetText(text_page.get(), 0, actual_count, actual_buffer.data()));
  EXPECT_THAT(actual_buffer, ElementsAreArray(expected));
}
```

Good:

```cpp
// Good: Expected character array contains only text characters.
static constexpr std::array<FPDF_WCHAR, 5> kExpectedText = {'H', 'e', 'l', 'l', 'o'};

void TestExtractedText(pdfium::span<const FPDF_WCHAR> expected) {
  size_t expected_size = expected.size();
  int actual_count = FPDFText_CountChars(text_page.get());
  ASSERT_EQ(static_cast<int>(expected_size), actual_count);

  std::vector<FPDF_WCHAR> actual_buffer(actual_count + 1);
  ASSERT_EQ(actual_count + 1,
            FPDFText_GetText(text_page.get(), 0, actual_count, actual_buffer.data()));
  EXPECT_THAT(pdfium::span(actual_buffer).first(expected_size),
              ElementsAreArray(expected));
  EXPECT_EQ(0, actual_buffer.back());
}
```
