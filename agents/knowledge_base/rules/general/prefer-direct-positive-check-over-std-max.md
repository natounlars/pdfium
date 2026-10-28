---
name: pdfium/prefer-direct-positive-check-over-std-max
description: When checking signed offsets or integers in loop or branch conditions, test bounds directly (val > 0) instead of clamping with std::max
rubric: readability
severity: should_fix
---

**Rule.** When checking whether a signed offset, size, or integer is valid in
loop or conditional branches, test the positive bound directly (e.g. `val > 0`)
rather than clamping negative values to zero with `std::max(0, val)` to rely on
implicit truthiness checks (`while (val)` or `if (val)`).

**Why.** Direct relational comparisons such as `val > 0` make the validity
requirement explicit, eliminate unnecessary variable mutations, and avoid
redundant `std::max()` or clamping function calls.

## Examples

Bad:

```cpp
offset = GetDirectInteger(GetTrailer(), "Prev");
offset = std::max<FX_FILESIZE>(0, offset);
while (offset) {
  // ...
  offset = std::max<FX_FILESIZE>(0, GetNextOffset());
}
```

Good:

```cpp
offset = GetDirectInteger(GetTrailer(), "Prev");
while (offset > 0) {
  // ...
  offset = GetNextOffset();
}
```
