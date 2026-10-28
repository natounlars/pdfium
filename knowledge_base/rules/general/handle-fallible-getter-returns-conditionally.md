---
name: pdfium/handle-fallible-getter-returns-conditionally
description: When calling fallible getters, iterators, or lookup methods, check return values conditionally rather than asserting success with CHECK() or ignoring failures
rubric: correctness
severity: should_fix
---

**Rule.** When calling fallible getters, iterators, or lookup methods
(especially those populating out-parameters or querying document elements),
handle boolean return values conditionally using `if` or early returns rather
than asserting success with `CHECK()` or ignoring the result. Reserve `CHECK()`
strictly for invariants guaranteed to hold across all valid states and document
structures.

**Why.** Using `CHECK()` on fallible methods or iterators when success is not
strictly guaranteed crashes production when encountering unexpected or malformed
document structures. Conversely, ignoring return values risks operating on
uninitialized or stale out-parameters; conditional handling gracefully tolerates
missing or empty elements.

## Examples

Bad:

```cpp
CPVT_Line line;
CHECK(pIterator->GetLine(line));
ptNew = line.ptLine + ptOffset;
```

Good:

```cpp
CPVT_Line line;
if (pIterator->GetLine(line)) {
  ptNew = line.ptLine + ptOffset;
}
```
