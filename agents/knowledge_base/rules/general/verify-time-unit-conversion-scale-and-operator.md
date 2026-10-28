---
name: pdfium/verify-time-unit-conversion-scale-and-operator
description: When converting between time units such as seconds, milliseconds, and nanoseconds, verify the arithmetic operator direction and exact scale factor.
rubric: correctness
severity: should_fix
---

**Rule.** When performing arithmetic conversions between time units (such as
seconds, milliseconds, microseconds, or nanoseconds), ensure both the arithmetic
operator and the order of magnitude are correct for the direction of conversion.
Divide when converting from smaller to larger units (such as dividing
nanoseconds by 1,000,000 to obtain milliseconds) and multiply when converting
from larger to smaller units, using the exact power of 1,000 (10^3, 10^6, 10^9)
or dedicated named constants.

**Why.** Inverting the arithmetic operator (such as multiplying instead of
dividing) or using an incorrect order of magnitude produces invalid timestamp
and datetime values and risks numeric overflow.

## Examples

Bad:

```cpp
utLocal.wMillisecond = ts.tv_nsec * 100000;
```

Good:

```cpp
utLocal.wMillisecond = ts.tv_nsec / 1000000;
```
