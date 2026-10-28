---
name: pdfium/use-startswith-endswith-for-prefix-suffix
description: When matching prefix or suffix tokens in Python or Starlark strings, use startswith() or endswith() instead of substring searches like find() or in
rubric: readability
severity: nit
---

**Rule.** In Python and Starlark scripts, use `startswith()` or `endswith()`
instead of general substring searches (such as `.find(...) != -1` or `in`) or
manual slice comparisons when matching prefix or suffix tokens in structured
identifier strings like builder, platform, or file names.

**Why.** Prefix and suffix matching with `startswith()` and `endswith()` avoids
unintended matches when tokens appear in the middle of identifier names (such as
matching 'win' inside 'darwin'), clearly communicates boundary intent, and
adheres to standard Python and Starlark idioms.

## Examples

Bad:

```cpp
if name.find("win") != -1:
    properties.update({"selected_tests_only": True})

if name[-4:] == ".png":
    process_image(name)
```

Good:

```cpp
if name.startswith("win"):
    properties.update({"selected_tests_only": True})

if name.endswith(".png"):
    process_image(name)
```
