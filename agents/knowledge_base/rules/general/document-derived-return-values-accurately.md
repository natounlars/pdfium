---
name: pdfium/document-derived-return-values-accurately
description: When commenting functions that transform or clip inputs, describe return values as derived from parameters rather than returning the parameter itself
rubric: readability
severity: nit
---

**Rule.** When documenting functions that calculate, transform, clamp, or clip
inputs to produce a new value, accurately describe the return value as being
derived or calculated based on the input parameters. Do not state that the
function returns the parameter itself (such as stating it 'returns `param`')
when the input is passed by const reference or value and a new or modified value
is returned.

**Why.** Stating that a function returns an input parameter is misleading when
the parameter is passed by const reference or value and the function computes a
new derived result. Precise documentation clarifies data flow, parameter
immutability, and return value semantics for callers without requiring them to
read the function implementation.

## Examples

Bad:

```cpp
// Hard clips and returns `curr_pos`, attempting to recalculate the x and y
// values such that both x and y values are within [-kMaxPos, kMaxPos]
// boundaries and the slope of the line connecting `prev_pos` and `curr_pos`
// remains the same.
CFX_PointF HardClipScaled(const CFX_PointF& prev_pos,
                          const CFX_PointF& curr_pos);
```

Good:

```cpp
// Hard clips and returns a value based on `curr_pos`, attempting to recalculate
// the x and y values such that both x and y values are within [-kMaxPos,
// kMaxPos] boundaries, and the slope of the line connecting `prev_pos` and
// `curr_pos` remains the same.
CFX_PointF HardClipScaled(const CFX_PointF& prev_pos,
                          const CFX_PointF& curr_pos);
```
