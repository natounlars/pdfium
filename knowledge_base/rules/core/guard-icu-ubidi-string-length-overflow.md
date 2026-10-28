---
name: pdfium/core/guard-icu-ubidi-string-length-overflow
description: When sizing buffers for ICU ubidi_openSized from WideString, use converted UTF-16 length and check against INT32_MAX divided by kIcuRunSize
rubric: testing
severity: should_fix
---

**Rule.** When passing string lengths to ICU's `ubidi_openSized()` or preparing
text for UTF-16 APIs from a `WideString`, use the converted UTF-16 code unit
length (e.g. `FX_UTF16Encode().size()`) rather than `WideString::GetLength()`.
Always verify with `CHECK_LE` that the length does not exceed
`std::numeric_limits<int32_t>::max() / (sizeof(int32_t) * 3)` before casting to
`int32_t`.

**Why.** On platforms where `wchar_t` is 32-bit (such as Linux and macOS),
`WideString` stores UTF-32 code points where supplementary characters take one
element, but in UTF-16 they expand into surrogate pairs (2 code units). Using
`WideString::GetLength()` underestimates the required UTF-16 buffer size.
Additionally, ICU's `ubidi_openSized()` multiplies length by internal run size
constants when allocating memory, so bounding length against `INT32_MAX /
kIcuRunSize` prevents internal integer overflow.

## Examples

Bad:

```cpp
// Bad: Uses WideString length (underestimates UTF-16 size for surrogate pairs)
// and lacks integer overflow check against ICU internal run size.
paragraph_bidi_.reset(
    ubidi_openSized(static_cast<int32_t>(paragraph_text.GetLength()), 0,
                    &status));
```

Good:

```cpp
// Good: Uses UTF-16 encoded length and bounds against INT32_MAX / kIcuRunSize.
utf16_text_ = FX_UTF16Encode(paragraph_text.AsStringView());

constexpr size_t kIcuRunSize = sizeof(int32_t) * 3;
CHECK_LE(utf16_text_.size(),
         std::numeric_limits<int32_t>::max() / kIcuRunSize);

ScopedUBiDi local_bidi(
    ubidi_openSized(static_cast<int32_t>(utf16_text_.size()), 0,
                    &status));
```
