---
name: pdfium/adapt-copied-upstream-comments
description: When porting or adapting upstream code, configuration, or variables, update accompanying comments to match downstream adjustments and omit obsolete platform references
rubric: readability
severity: should_fix
---

**Rule.** When porting or adapting code, build variables, dependency definitions
(such as in DEPS), or configuration from upstream repositories (such as
Chromium), update accompanying comments to match downstream modifications.
Remove references to omitted platforms, flags, targets, or conditions that do
not apply downstream.

**Why.** Verbatim copy-pasting of upstream comments into modified downstream
code or configuration creates misleading documentation that references
irrelevant platforms or non-existent build conditions.

## Examples

Bad:

```cpp
# Pull in Android native toolchain dependencies for Chrome OS too, so we can
# build ARC++ support libraries.
'checkout_android_native_support': 'checkout_android',
```

Good:

```cpp
# Pull in Android native toolchain dependencies, so we can build ARC++
# support libraries.
'checkout_android_native_support': 'checkout_android',
```
