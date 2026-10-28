---
name: pdfium/no-unused-python-imports
description: When writing or modifying Python scripts, remove unused import statements and imported symbols that are not referenced in the file.
rubric: readability
severity: nit
---

**Rule.** Do not leave unused imports in Python scripts. Remove any imported
modules, classes, functions, or variables that are not referenced elsewhere in
the file.

**Why.** Unused imports introduce clutter, can pull in unnecessary dependencies,
and mislead readers into thinking unused modules or packages are required to run
the script.

## Examples

Bad:

```cpp
import os
from pathlib import Path
import sys

def print_env():
  print(os.environ)
```

Good:

```cpp
import os

def print_env():
  print(os.environ)
```
