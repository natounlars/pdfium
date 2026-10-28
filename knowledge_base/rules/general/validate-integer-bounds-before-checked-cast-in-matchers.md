---
name: pdfium/validate-integer-bounds-before-checked-cast-in-matchers
description: When writing test matchers or boolean validation predicates, validate integer bounds before calling checked_cast to return false rather than aborting
rubric: correctness
severity: should_fix
---

**Rule.** In test matchers, GMock predicate helpers, or boolean validation
functions where malformed input should cleanly indicate a non-match, do not rely
on checked_cast alone to convert unverified integer values. Explicitly validate
that values are non-negative and in range (e.g. val >= 0 or via
pdfium::IsValueInRangeForNumericType) before casting, allowing the function to
return false rather than crashing via a CHECK failure.

**Why.** pdfium::checked_cast<T> and base::checked_cast<T> execute fatal CHECK
assertions when a value is out of range for the destination type. Calling
checked_cast on unvalidated data in matchers or predicates causes the test
process to abort immediately instead of gracefully reporting a match failure.

## Examples

Bad:

```cpp
MATCHER_P(HasMatchingLength, expected_len, "") {
  RetainPtr<const CPDF_Number> num = arg->GetDict()->GetNumberFor("Length");
  if (!num) {
    return false;
  }
  // Crashes via CHECK failure if GetInteger() returns a negative value.
  return pdfium::checked_cast<size_t>(num->GetInteger()) == expected_len;
}
```

Good:

```cpp
MATCHER_P(HasMatchingLength, expected_len, "") {
  RetainPtr<const CPDF_Number> num = arg->GetDict()->GetNumberFor("Length");
  if (!num || !num->IsInteger()) {
    return false;
  }
  int length = num->GetInteger();
  return length >= 0 && pdfium::checked_cast<size_t>(length) == expected_len;
}
```
