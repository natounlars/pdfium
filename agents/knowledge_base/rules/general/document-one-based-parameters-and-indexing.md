---
name: pdfium/document-one-based-parameters-and-indexing
description: When functions accept 1-based indices, page/month numbers, or offset parameters, document the 1-based convention with comments or range assertions
rubric: readability
severity: nit
---

**Rule.** Document 1-based indexing, 1-based counter parameters (such as
calendar months, page numbers, line numbers, or 1-based character positions),
and offset conventions with an explicit comment or validate them with range
assertions. When refactoring or removing runtime assertions (such as DCHECKs)
that previously made the expected parameter range evident, ensure an explanatory
comment remains to clarify expressions like array[index - 1].

**Why.** In C++, indexing and container offsets are conventionally 0-based. When
a function or data structure expects 1-based inputs, omitting explicit comments
or assertions makes offset calculations like array[index - 1] ambiguous and
invites off-by-one bugs.

## Examples

Bad:

```cpp
// Ambiguous whether iMonth is 0-based (0..11) or 1-based (1..12).
int32_t DaysBeforeMonthInYear(int32_t iYear, uint8_t iMonth) {
  pdfium::span<const int32_t> p = FX_IsLeapYear(iYear)
                                      ? pdfium::make_span(kDaysBeforeLeapMonth)
                                      : pdfium::make_span(kDaysBeforeMonth);
  return p[iMonth - 1];
}
```

Good:

```cpp
int32_t DaysBeforeMonthInYear(int32_t iYear, uint8_t iMonth) {
  pdfium::span<const int32_t> p = FX_IsLeapYear(iYear)
                                      ? pdfium::make_span(kDaysBeforeLeapMonth)
                                      : pdfium::make_span(kDaysBeforeMonth);
  // Note: iMonth is one-based.
  return p[iMonth - 1];
}
```
