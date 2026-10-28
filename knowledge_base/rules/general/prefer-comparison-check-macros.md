---
name: pdfium/prefer-comparison-check-macros
description: When asserting invariants with CHECK or DCHECK, use operator-specific macros like CHECK_EQ, split conjoined boolean expressions into separate assertions, and maintain consistent operand ordering
rubric: readability
severity: should_fix
---

**Rule.** Prefer operator-specific assertion macros (`CHECK_EQ`, `CHECK_NE`,
`CHECK_LT`, `CHECK_LE`, `CHECK_GT`, `CHECK_GE`, and their `DCHECK_*` or
`DPCHECK_*` counterparts) over passing binary comparison expressions (`==`,
`!=`, `<`, `<=`, `>`, `>=`) into plain `CHECK()`, `DCHECK()`, or `DPCHECK()`.
Include `core/fxcrt/check_op.h` when using operator check macros. Additionally,
split conjoined boolean expressions (`DCHECK(a && b)`) into separate assertion
statements (`DCHECK(a); DCHECK(b);`), and maintain consistent operand ordering
(such as actual vs. expected value) across adjacent assertions.

**Why.** Operator-specific check macros evaluate and log both evaluated operand
values (actual vs. expected) upon assertion failure, providing immediate,
actionable diagnostic context in crash logs, test failures, and debug output
instead of only reporting a boolean mismatch. Splitting compound `&&` assertions
pinpoints the exact sub-condition that failed, and maintaining consistent
operand ordering across adjacent checks improves readability and scannability.

## Examples

Bad:

```cpp
#include "core/fxcrt/check.h"

// Generic binary comparisons discard operand values in crash logs:
CHECK(offset < buffer.size());
DCHECK(actual_size == expected_size);

// Conjoined assertions hide which sub-condition failed:
DCHECK(bitmap_alpha >= 0 && bitmap_alpha <= 255);

// Inconsistent operand ordering across adjacent checks:
DCHECK_EQ(width, m_pBitmap->GetWidth());
DCHECK_EQ(m_pOriginalBitmap->GetFormat(), FXDIB_Format::kRgb);
```

Good:

```cpp
#include "core/fxcrt/check_op.h"

// Operator-specific macros log both evaluated operands on failure:
CHECK_LT(offset, buffer.size());
DCHECK_EQ(actual_size, expected_size);

// Separate assertions pinpoint the exact failing sub-condition:
DCHECK_GE(bitmap_alpha, 0);
DCHECK_LE(bitmap_alpha, 255);

// Consistent operand ordering across adjacent checks:
DCHECK_EQ(width, m_pBitmap->GetWidth());
DCHECK_EQ(FXDIB_Format::kRgb, m_pOriginalBitmap->GetFormat());
```
