---
name: pdfium/document-non-obvious-value-ranges-and-edge-cases
description: When defining fields or computing spans with non-obvious value ranges, inclusive bounds, 1-based offsets, or sentinels, document edge cases and valid ranges in comments
rubric: readability
severity: nit
---

**Rule.** When declaring struct fields, return values, or performing index and
span arithmetic with non-obvious value ranges, 1-based offsets, unconventional
remainder encodings (such as `[1, 8]`), inclusive bounds (such as `end - start +
1`), or sentinel values (such as `-1` representing an empty range), add an
explanatory comment. Document the valid value range, encoding conventions, and
how edge cases (such as zero-length ranges, single-element spans, or exact
multiples) are safely represented and resolved.

**Why.** Readers and callers naturally assume conventional zero-based indexing,
standard remainder ranges (`[0, N-1]`), and exclusive span bounds. Non-standard
ranges, inclusive arithmetic, and sentinel values are subtle and easily mistaken
for off-by-one errors or out-of-bounds bugs. Explicit comments clarify valid
ranges and confirm to reviewers that edge-case handling is intentional and safe.

## Examples

Bad:

```cpp
// Variant 1: Struct field and helper with non-standard value range ([1, 8])
struct LineLayout {
  uint32_t full_bytes;
  uint32_t last_byte_bits;
};

LineLayout GetLineLayout(uint32_t width) {
  return LineLayout{.full_bytes = (width - 1) / 8,
                    .last_byte_bits = ((width - 1) & 7) + 1};
}

// Variant 2: Span calculation with inclusive bounds and -1 sentinel
int32_t line_start = line->line_info_.nBeginWordIndex;
int32_t line_length = line->line_info_.nEndWordIndex - line_start + 1;
pdfium::span<const std::unique_ptr<CPVT_WordInfo>> words =
    GetWordRangeSpan(line_start, line_length);
```

Good:

```cpp
// Variant 1: Documented valid range and multiple-of-8 edge case
struct LineLayout {
  uint32_t full_bytes;
  // Range of values is [1, 8].
  uint32_t last_byte_bits;
};

LineLayout GetLineLayout(uint32_t width) {
  // When `width` is a multiple of 8, full_bytes = (width/8) - 1 and
  // last_byte_bits = 8.
  return LineLayout{.full_bytes = (width - 1) / 8,
                    .last_byte_bits = ((width - 1) & 7) + 1};
}

// Variant 2: Documented inclusive bounds and empty-range sentinel behavior
int32_t line_start = line->line_info_.nBeginWordIndex;
// `nEndWordIndex` is inclusive. Thus, `line_start == nEndWordIndex` implies
// a single-word line (length 1), except for the special case where both are
// -1 (representing an empty line), which also computes to length 1 but
// safely yields an empty span due to internal clamping in GetWordRangeSpan().
int32_t line_length = line->line_info_.nEndWordIndex - line_start + 1;
pdfium::span<const std::unique_ptr<CPVT_WordInfo>> words =
    GetWordRangeSpan(line_start, line_length);
```
