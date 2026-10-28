---
name: pdfium/document-external-tool-dependencies-in-scripts
description: When writing or updating utility and testing scripts that invoke external command-line tools, document required external binaries and PATH prerequisites in the module docstring.
rubric: readability
severity: nit
---

**Rule.** When writing or modifying utility or test scripts that invoke external
command-line tools or non-standard binaries (e.g., via `subprocess`), document
all required external tools and prerequisites expected on `PATH` in the
top-level module docstring.

**Why.** Scripts that invoke external command-line utilities fail at runtime if
those tools are missing from the developer's environment; documenting
prerequisites in the module docstring makes environment requirements immediately
visible before running the script.

## Examples

Bad:

```cpp
"""
Convert PDF files to .in format on a best-effort basis.
"""

import subprocess

def run_clean(pdf_path, tmp_path):
  subprocess.run(['mutool', 'clean', '-a', pdf_path, tmp_path])
```

Good:

```cpp
"""
Convert PDF files to .in format on a best-effort basis.

Requires `mutool` on PATH.
"""

import subprocess

def run_clean(pdf_path, tmp_path):
  subprocess.run(['mutool', 'clean', '-a', pdf_path, tmp_path])
```
