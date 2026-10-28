---
name: pdfium/early-return-from-switch-default
description: When dispatching or creating objects in a switch statement, return early from the default branch instead of falling through to post-switch null checks
rubric: readability
severity: nit
---

**Rule.** When handling object creation or dispatch in a switch statement,
return early (with nullptr, false, std::nullopt, or an error sentinel) from the
default: branch on unhandled or invalid cases. Do not fall through with an
uninitialized or null variable and perform redundant post-switch checks before
processing or returning the result.

**Why.** Returning early from unhandled switch default cases simplifies control
flow, removes mutable intermediate state and redundant post-switch condition
checks, and ensures subsequent caching or processing logic only runs on valid
instances.

## Examples

Bad:

```cpp
RetainPtr<CPDF_Pattern> pattern;
switch (pPatternObj->GetDict()->GetIntegerFor("PatternType")) {
  case CPDF_Pattern::kTiling:
    pattern = pdfium::MakeRetain<CPDF_TilingPattern>(...);
    break;
  case CPDF_Pattern::kShading:
    pattern = pdfium::MakeRetain<CPDF_ShadingPattern>(...);
    break;
}
if (pattern) {
  m_PatternMap[pPatternObj].Reset(pattern.Get());
}
return pattern;
```

Good:

```cpp
RetainPtr<CPDF_Pattern> pattern;
switch (pPatternObj->GetDict()->GetIntegerFor("PatternType")) {
  case CPDF_Pattern::kTiling:
    pattern = pdfium::MakeRetain<CPDF_TilingPattern>(...);
    break;
  case CPDF_Pattern::kShading:
    pattern = pdfium::MakeRetain<CPDF_ShadingPattern>(...);
    break;
  default:
    return nullptr;
}
m_PatternMap[pPatternObj].Reset(pattern.Get());
return pattern;
```
