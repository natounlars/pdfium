---
name: pdfium/simplify-redundant-backend-test-expectations
description: When test expectations across different rendering or configuration backends converge to identical values, replace conditional lambdas or ternary checks with a single constant
rubric: readability
severity: nit
---

**Rule.** When defining test expectations (such as checksums or golden outputs)
across multiple rendering or configuration backends, simplify conditional
lambdas, ternary expressions, or helper branching into a single direct constant
if all branches return the same expected value. Do not retain backend-specific
conditional checks when the expected output is identical across backends.

**Why.** Redundant conditional branching returning identical values across all
branches adds unnecessary boilerplate and obscures whether backend behavior
actually diverges or remains uniform.

## Examples

Bad:

```cpp
const char* hori_stretched_checksum = []() {
  if (CFX_DefaultRenderDevice::UseSkiaRenderer()) {
    return "48ef9205941ed19691ccfa00d717187e";
  }
  return "48ef9205941ed19691ccfa00d717187e";
}();
```

Good:

```cpp
static const char kHoriStretchedChecksum[] =
    "48ef9205941ed19691ccfa00d717187e";
```
