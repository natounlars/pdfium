---
name: pdfium/prefer-count-minus-one-over-index-plus-one
description: When checking whether a 0-based index has reached the final element of a positive count, compare `index == count - 1` rather than `index + 1 == count`
rubric: correctness
severity: should_fix
---

**Rule.** When checking whether a 0-based index or counter has reached the final
element against a positive bound or count, compare `index == count - 1` instead
of `index + 1 == count`. Avoid adding 1 to indices or counters on the left-hand
side of equality comparisons where the addition could risk integer overflow.

**Why.** Evaluating `index + 1` risks integer overflow (or signed integer
overflow undefined behavior) if `index` reaches the maximum representable value
of its type. Subtracting 1 from a known positive count or dimension safely
avoids overflow on the index variable.

## Examples

Bad:

```cpp
// Bad: Adding 1 to the index risks integer overflow if pass or row_num is at max value.
if (((pass + 1) == context->number_of_passes_) &&
    ((row_num + 1) == context->height_)) {
  context->delegate_->PngFinishedDecoding();
}
```

Good:

```cpp
// Good: Subtracting 1 from positive counts avoids integer overflow on index increments.
if ((pass == (context->number_of_passes_ - 1)) &&
    (row_num == (context->height_ - 1))) {
  context->delegate_->PngFinishedDecoding();
}
```
