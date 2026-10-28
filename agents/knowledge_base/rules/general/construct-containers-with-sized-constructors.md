---
name: pdfium/construct-containers-with-sized-constructors
description: When populating containers like DataVector or std::vector, construct them with sized constructors near point of use rather than default-constructing and calling resize
rubric: readability
severity: nit
---

**Rule.** Declare container variables (such as DataVector or std::vector) close
to their point of use and initialize them directly using their sized constructor
(e.g. DataVector<T> result(size);) rather than default-constructing at function
entry and subsequently calling .resize(). For early-exit branches before
container construction, return {} or inline initializer lists directly instead
of returning a pre-declared container variable.

**Why.** Direct sized construction at the point of use avoids redundant default
construction and separate resize reallocations while keeping variable scope
minimal. Returning {} or inline initializer lists on early error or boundary
exits avoids keeping an unpopulated container in scope across the entire
function.

## Examples

Bad:

```cpp
DataVector<uint8_t> result;
if (src_span.empty()) {
  return result;
}
if (src_span.size() == 1) {
  result.resize(3);
  result[0] = 0;
  result[1] = src_span[0];
  result[2] = 128;
  return result;
}
result.resize(estimated_size.ValueOrDie());
```

Good:

```cpp
if (src_span.empty()) {
  return {};
}
if (src_span.size() == 1) {
  return {0, src_span[0], 128};
}
DataVector<uint8_t> result(estimated_size.ValueOrDie());
```
