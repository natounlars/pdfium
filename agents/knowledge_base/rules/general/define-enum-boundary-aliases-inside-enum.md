---
name: pdfium/define-enum-boundary-aliases-inside-enum
description: When validating enum bounds or default fallbacks, define kMinValue, kMaxValue, and kDefaultValue aliases directly inside the enum declaration
rubric: readability
severity: nit
---

**Rule.** When an enumeration requires bounds checking, range clamping, or
default-value fallback validation, define `kMinValue`, `kMaxValue`, and/or
`kDefaultValue` enumerator aliases directly inside the enum declaration rather
than declaring separate file-level or local constants in `.cpp` files.

**Why.** Placing boundary and default aliases within the enum declaration keeps
range limits and fallbacks coupled with the enum definition, ensuring that
adding or reordering enumerators immediately signals the need to update boundary
values and preventing out-of-sync checks across call sites.

## Examples

Bad:

```cpp
// In header:
enum class TextPosition {
  kCaption = 0,
  kNoIcon = 1,
  kOverlaid = 6,
};

// In .cpp:
constexpr int kCaption = fxcrt::to_underlying(TextPosition::kCaption);
constexpr int kMaxValue = fxcrt::to_underlying(TextPosition::kOverlaid);
int value = dict_ ? dict_->GetIntegerFor("TP", kCaption) : kCaption;
if (value < kCaption || value > kMaxValue) {
  value = kCaption;
}
```

Good:

```cpp
// In header:
enum class TextPosition {
  kCaption = 0,
  kNoIcon = 1,
  kOverlaid = 6,
  kMinValue = kCaption,
  kMaxValue = kOverlaid,
  kDefaultValue = kCaption,
};

// In .cpp:
constexpr int kDefault = fxcrt::to_underlying(TextPosition::kDefaultValue);
constexpr int kMin = fxcrt::to_underlying(TextPosition::kMinValue);
constexpr int kMax = fxcrt::to_underlying(TextPosition::kMaxValue);
int value = dict_ ? dict_->GetIntegerFor("TP", kDefault) : kDefault;
if (value < kMin || value > kMax) {
  value = kDefault;
}
```
