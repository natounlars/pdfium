---
name: pdfium/reserve-capacity-when-length-known
description: When constructing or populating strings or containers with a known or bounded size, preallocate capacity using Reserve() or reserve() before appending
rubric: safety
severity: should_fix
---

**Rule.** When constructing or populating strings (such as `ByteString`,
`WideString`, or `std::string`) or dynamic containers (such as `std::vector`,
`DataVector`, or `FixedSizeDataVector`) through incremental appending,
concatenation, or loops, preallocate capacity in advance using `.Reserve()` or
`.reserve()` whenever the final size, element count, or bound is known or
computable. Validate that signed counts are non-negative before reserving.

**Why.** Preallocating capacity avoids repeated heap reallocations, memory
fragmentation, and element copying overhead as items are added via
`push_back()`, `emplace_back()`, `append()`, or `+=`.

## Examples

Bad:

```cpp
// Bad: Appending to strings and vectors in loops without reserving capacity.
WideString result;
for (const wchar_t wc : title) {
  result += wc > 0x20 ? wc : 0x20;
}

std::vector<Run> runs;
for (int32_t i = 0; i < run_count; ++i) {
  runs.push_back(GetRun(i));
}
```

Good:

```cpp
// Good: Preallocate capacity using Reserve() / reserve() before incremental appends.
WideString result;
result.Reserve(title.GetLength());
for (const wchar_t wc : title) {
  result += std::max(wc, static_cast<wchar_t>(0x20));
}

std::vector<Run> runs;
runs.reserve(run_count);
for (int32_t i = 0; i < run_count; ++i) {
  runs.push_back(GetRun(i));
}
```
