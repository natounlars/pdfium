---
name: pdfium/one-assignment-per-line
description: When assigning multiple variables to the same value, write separate assignment statements per line instead of chaining assignments
rubric: readability
severity: nit
---

**Rule.** Avoid chaining multiple variable assignments in a single statement
(such as `a = b = 0;` or `x = y = value;`). Write each assignment as a separate
statement on its own line.

**Why.** Chained assignments on a single line obscure variable mutations and
make code harder to scan, debug, and diff than clear, individual assignment
statements.

## Examples

Bad:

```cpp
m_SrcWidth = m_SrcHeight = 0;
m_SrcComponents = m_SrcBPC = 0;
```

Good:

```cpp
m_SrcWidth = 0;
m_SrcHeight = 0;
m_SrcComponents = 0;
m_SrcBPC = 0;
```
