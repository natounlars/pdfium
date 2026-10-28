---
name: pdfium/avoid-leading-global-scope-qualification-std
description: 'When referencing standard library types or functions, use std:: directly rather than prefixing with a leading global scope operator ::std::'
rubric: readability
severity: should_fix
---

**Rule.** Do not qualify standard library types, templates, or functions with a
leading global scope operator (`::std::`); use `std::` directly. Reserve leading
`::` qualification strictly for rare situations where it is necessary to
disambiguate name collisions with an identically named nested namespace or
member.

**Why.** Leading global scope operators (`::std::`) add visual clutter without
providing value, as `std` is universally recognized as the standard library
namespace. Standard `std::` qualification is preferred across the project and
aligns with style guidelines (e.g. Abseil Tips of the Week #119 and #130).

## Examples

Bad:

```cpp
void PrintTo(const ByteString& str, ::std::ostream* os);
::std::unique_ptr<FxFont> font = ::std::make_unique<FxFont>();
```

Good:

```cpp
void PrintTo(const ByteString& str, std::ostream* os);
std::unique_ptr<FxFont> font = std::make_unique<FxFont>();
```
