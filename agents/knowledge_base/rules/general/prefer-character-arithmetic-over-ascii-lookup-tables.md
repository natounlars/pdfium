---
name: pdfium/prefer-character-arithmetic-over-ascii-lookup-tables
description: When generating or indexing contiguous ASCII characters like letters or digits from an offset, compute them using character arithmetic instead of lookup tables
rubric: readability
severity: should_fix
---

**Rule.** Do not define explicit lookup arrays or character tables for
contiguous ASCII sequences (such as uppercase letters 'A'-'Z', lowercase letters
'a'-'z', or digits '0'-'9'). Compute the target character directly using
character offset arithmetic (e.g., 'A' + offset or '0' + digit).

**Why.** ASCII uppercase letters, lowercase letters, and digits are guaranteed
to be contiguous in standard C++. Direct character arithmetic is idiomatic,
concise, and avoids the boilerplate, lookup overhead, and static storage of
redundant character lookup tables.

## Examples

Bad:

```cpp
// Redundant lookup table for contiguous uppercase ASCII letters.
static constexpr auto kCharset = std::to_array<char>(
    {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M',
     'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z'});

ByteString tag;
for (size_t i = 0; i < kTagLength; ++i) {
  tag += kCharset[random_generator.Generate() % 26];
}
```

Good:

```cpp
// Compute character directly via character offset arithmetic.
ByteString tag;
for (size_t i = 0; i < kTagLength; ++i) {
  tag += 'A' + (random_generator.Generate() % 26);
}
```
