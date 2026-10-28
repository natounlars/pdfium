---
name: pdfium/validate-untrusted-integers-before-enum-cast
description: When converting integers from untrusted PDF dictionaries, arrays, or streams to an enum class, validate against valid enumerator bounds before casting
rubric: safety
severity: should_fix
---

**Rule.** When reading or converting integer values from untrusted PDF objects
(such as via `GetIntegerFor()`, `GetIntegerBy()`, `GetIntegerAt()`, or
`GetInteger()`) to an `enum` or `enum class`, validate that the raw value falls
within the valid enumerator bounds (e.g. between `kMinValue` and `kMaxValue`)
before performing `static_cast<EnumType>()`. Fall back to a safe default
enumerator (such as `kDefault` or `kDefaultValue`) or return an error indicator
if the integer is out of range.

**Why.** Untrusted PDF files can contain arbitrary, corrupted, or out-of-range
integer values. Casting an unvalidated integer directly to an enum or enum class
creates invalid enumerator values that bypass exhaustive `switch` case labels,
trigger `NOTREACHED()` terminations or assertion failures, and cause undefined
behavior or out-of-bounds lookups downstream.

## Examples

Bad:

```cpp
// In getter:
CPDF_ApSettings::TextPosition CPDF_ApSettings::GetTextPosition() const {
  constexpr int kCaption =
      fxcrt::to_underlying(CPDF_ApSettings::TextPosition::kCaption);
  // Unchecked cast: out-of-range integer from untrusted dictionary.
  return static_cast<TextPosition>(
      dict_ ? dict_->GetIntegerFor("TP", kCaption) : kCaption);
}

// In caller:
switch (control->GetTextPosition()) {
  case TextPosition::kCaption: return ButtonStyle::kLabel;
  case TextPosition::kIcon: return ButtonStyle::kIcon;
}
NOTREACHED();
```

Good:

```cpp
// In getter:
CPDF_ApSettings::TextPosition CPDF_ApSettings::GetTextPosition() const {
  constexpr int kDefault = fxcrt::to_underlying(TextPosition::kDefaultValue);
  constexpr int kMin = fxcrt::to_underlying(TextPosition::kMinValue);
  constexpr int kMax = fxcrt::to_underlying(TextPosition::kMaxValue);
  int value = dict_ ? dict_->GetIntegerFor("TP", kDefault) : kDefault;
  if (value < kMin || value > kMax) {
    value = kDefault;
  }
  return static_cast<TextPosition>(value);
}

// In caller:
switch (control->GetTextPosition()) {
  case TextPosition::kCaption: return ButtonStyle::kLabel;
  case TextPosition::kIcon: return ButtonStyle::kIcon;
}
NOTREACHED();
```
