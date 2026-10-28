---
name: pdfium/deps/negative-include-rules-in-subsystem-deps
description: When enforcing that a subsystem is standalone without dependencies on higher-level components, add negative include rules ('-<path>') to its own DEPS file
rubric: design
severity: nit
---

**Rule.** When enforcing that a component or subsystem is standalone (must not
depend on sibling or higher-level directories), add negative include rules
('-<path>') in that subsystem's own DEPS file. Do not rely solely on restricting
outbound references from parent directories or blocking callers from including
the subsystem, as include_rules in a DEPS file govern only outgoing #include
statements from within its directory tree.

**Why.** include_rules in a DEPS file restrict outgoing #include statements
originating from source files in that directory and its subdirectories. Adding a
negative include rule to a parent or sibling DEPS file only prevents external
code from including the component, but fails to prevent the component itself
from taking disallowed dependencies on higher-level layers.

## Examples

Bad:

```cpp
# xfa/DEPS
include_rules = [
  # Attempting to make fwl standalone only by restricting xfa from including it:
  '-xfa/fwl',
]
```

Good:

```cpp
# xfa/fwl/DEPS
include_rules = [
  # Enforcing that fwl does not include higher-level components:
  '-xfa/fxfa',
]
```
