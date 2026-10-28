---
name: pdfium/avoid-single-caller-default-arguments
description: When declaring functions, internal helpers, or build macros with few or single callers, avoid default parameter values and require explicit arguments at call sites
rubric: readability
severity: should_fix
---

**Rule.** Do not declare default parameter values in function declarations,
test/internal helpers, or build macros when only one or a few call sites rely on
the default or when all callers pass arguments explicitly. Require explicit
arguments in declarations and update existing call sites to pass explicit values
or dedicated options structures instead.

**Why.** Default parameter values add interface noise, obscure call-site intent,
and create dead API optionality when only one or a few callers use the fallback.
Requiring explicit arguments keeps configuration visible at call sites, avoids
accidental omissions, and simplifies helper signatures across C++ functions and
Starlark build scripts.

## Examples

Bad:

```cpp
// C++: Default parameters on functions/helpers with single or few callers
static FXCODEC_STATUS StartDecode(
    RetainPtr<CFX_DIBitmap> bitmap,
    bool reject_large_regions_when_fuzzing = false);

void SetUpBrotli(bool brotli = true, int version = 6);

# Starlark: Default parameter on internal helper where all callers pass explicitly
def pdfium_internal_builder(name, bucket, enable_resultdb = False):
    ...
```

Good:

```cpp
// C++: Require explicit parameters at declarations and call sites
static FXCODEC_STATUS StartDecode(
    RetainPtr<CFX_DIBitmap> bitmap,
    bool reject_large_regions_when_fuzzing);

void SetUpBrotli(bool brotli, int version);
SetUpBrotli(/*brotli=*/true, /*version=*/6);

# Starlark: Explicit parameter without unneeded default fallback
def pdfium_internal_builder(name, bucket, enable_resultdb):
    ...
```
