---
name: pdfium/core/assert-stream-length-metadata-matches-actual-size
description: When testing PDF stream dictionary length metadata like /Length1, assert that dictionary integer values exactly match the stream's actual raw size
rubric: correctness
severity: should_fix
---

**Rule.** When testing or validating PDF stream dictionary entries that record
stream lengths (such as /Length or /Length1), assert that the dictionary integer
value exactly equals the stream's actual byte size (e.g. via
AsStream()->GetRawSize()). Do not independently test both the metadata length
and the actual stream size against an allowed range without asserting exact
equality between them.

**Why.** Stream dictionary metadata entries like /Length and /Length1 define the
exact byte length of stream payloads and embedded font programs. Checking only
that both the stream size and dictionary metadata fall within an allowed numeric
range allows discrepancies and metadata corruption to pass undetected.

## Examples

Bad:

```cpp
MATCHER_P2(StreamSizeIsWithinRange, min_size, max_size, "") {
  RetainPtr<const CPDF_Number> length1 =
      arg->GetDict()->GetNumberFor("Length1");
  if (!length1 || length1->GetInteger() < min_size ||
      length1->GetInteger() >= max_size) {
    return false;
  }
  size_t actual_size = arg->AsStream()->GetRawSize();
  return actual_size >= min_size && actual_size < max_size;
}
```

Good:

```cpp
MATCHER_P2(StreamSizeIsWithinRange, min_size, max_size, "") {
  size_t actual_size = arg->AsStream()->GetRawSize();
  if (actual_size < min_size || actual_size >= max_size) {
    return false;
  }
  RetainPtr<const CPDF_Number> length1 =
      arg->GetDict()->GetNumberFor("Length1");
  if (!length1) {
    return false;
  }
  return pdfium::checked_cast<size_t>(length1->GetInteger()) == actual_size;
}
```
