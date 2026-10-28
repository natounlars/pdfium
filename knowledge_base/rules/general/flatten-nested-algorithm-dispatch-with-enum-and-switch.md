---
name: pdfium/flatten-nested-algorithm-dispatch-with-enum-and-switch
description: When complex nested conditional branching dispatches multi-line algorithm variants across condition combinations, evaluate conditions into a local enum class and dispatch with switch
rubric: design
severity: should_fix
---

**Rule.** When complex branching logic executes distinct multi-line algorithms
across combinations of conditions at uneven nesting levels, separate condition
selection from execution. Resolve the condition combinations into a local enum
class first, then dispatch execution using a flat switch statement so all
algorithm variants remain at the same indentation level.

**Why.** Deep and asymmetrically nested if/else branches executing large,
similar algorithm bodies obscure control flow and make implementations hard to
follow, audit, and compare. Resolving condition combinations into a local enum
and switching over it flattens the execution paths to a uniform indentation
level and enables compiler exhaustiveness checking.

## Examples

Bad:

```cpp
if (dst_aligned) {
  if (src_aligned) {
    if (s1 > d1) {
      // Loop algorithm variant 1.
      return true;
    }
    // Loop algorithm variant 2.
    return true;
  }
  // Loop algorithm variant 3.
  return true;
}
if (s1 > d1) {
  // Loop algorithm variant 4.
  return true;
}
```

Good:

```cpp
enum class ComposeOp {
  kDestAlignedSrcAlignedSrcGreaterThanDest,
  kDestAlignedSrcAlignedSrcLessThanEqualDest,
  kDestAlignedSrcNotAligned,
  kDestNotAlignedSrcGreaterThanDest,
};

ComposeOp op;
if (dst_aligned) {
  if (src_aligned) {
    op = s1 > d1 ? ComposeOp::kDestAlignedSrcAlignedSrcGreaterThanDest
                 : ComposeOp::kDestAlignedSrcAlignedSrcLessThanEqualDest;
  } else {
    op = ComposeOp::kDestAlignedSrcNotAligned;
  }
} else {
  op = ComposeOp::kDestNotAlignedSrcGreaterThanDest;
}

switch (op) {
  case ComposeOp::kDestAlignedSrcAlignedSrcGreaterThanDest: {
    // Loop algorithm variant 1.
    return true;
  }
  case ComposeOp::kDestAlignedSrcAlignedSrcLessThanEqualDest: {
    // Loop algorithm variant 2.
    return true;
  }
  case ComposeOp::kDestAlignedSrcNotAligned: {
    // Loop algorithm variant 3.
    return true;
  }
  case ComposeOp::kDestNotAlignedSrcGreaterThanDest: {
    // Loop algorithm variant 4.
    return true;
  }
}
```
