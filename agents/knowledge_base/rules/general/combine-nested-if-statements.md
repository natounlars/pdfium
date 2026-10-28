---
name: pdfium/combine-nested-if-statements
description: When writing nested ifs, sequential guards with identical exits, or else-if branches with identical bodies, combine conditions using && or || and remove empty branches
rubric: readability
severity: nit
---

**Rule.** Combine consecutive nested `if` statements without `else` blocks into
a single `if` condition using the `&&` operator. Similarly, combine sequential
guard statements or `if`/`else if` branches that execute identical bodies or
early exits (such as `return`, `break`, or `continue`) into a single condition
using the `||` operator. Eliminate dead empty `if`, `else if`, and `else` blocks
that perform no actions.

**Why.** Consolidating collapsible conditional checks with `&&` or `||` reduces
indentation levels, eliminates duplicated branch logic, and avoids visual
clutter while preserving short-circuit evaluation semantics. Removing dead empty
conditional branches clarifies control flow.

## Examples

Bad:

```cpp
// Nested conditionals:
if (xml_element) {
  if (!CheckForSharedFormInternal(depth + 1, xml_element, unsupported)) {
    return false;
  }
}

// Sequential guards or redundant else-if branches with identical bodies:
if (!pTextLayout) {
  return;
}
if (!pTextLayout->HasBlock()) {
  return;
}

if (pos == 0) {
  ++pos;
} else if (pos == 1) {
  ++pos;
} else {
}
```

Good:

```cpp
// Combined with &&:
if (xml_element &&
    !CheckForSharedFormInternal(depth + 1, xml_element, unsupported)) {
  return false;
}

// Combined with || and dead empty branch removed:
if (!pTextLayout || !pTextLayout->HasBlock()) {
  return;
}

if (pos == 0 || pos == 1) {
  ++pos;
}
```
