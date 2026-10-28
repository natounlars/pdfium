---
name: pdfium/prefix-test-helper-and-stub-names-with-subsystem
description: When defining test helper, mock, or stub classes and files, prefix names with the subsystem identifier rather than using generic names
rubric: readability
severity: nit
---

**Rule.** Name test helper, mock, and stub classes and files with their specific
subsystem or component prefix (e.g., CPVT_StubProvider in
cpvt_stub_provider.h/cpvt_stub_provider.cpp) rather than generic names (such as
StubProvider or stub_provider.h). Maintain consistent prefixing across both
symbol names and their corresponding source and header filenames.

**Why.** Generic names like stub_provider.h or StubProvider reduce symbol and
filename uniqueness across directories, increasing the risk of target and header
collisions and obscuring subsystem ownership.

## Examples

Bad:

```cpp
// core/fpdfdoc/BUILD.gn
sources = [
  ...
  "stub_provider.cpp",
  "stub_provider.h",
]

// core/fpdfdoc/stub_provider.h
class StubProvider final : public CPVT_VariableText::Provider {
  ...
};
```

Good:

```cpp
// core/fpdfdoc/BUILD.gn
sources = [
  ...
  "cpvt_stub_provider.cpp",
  "cpvt_stub_provider.h",
]

// core/fpdfdoc/cpvt_stub_provider.h
class CPVT_StubProvider final : public CPVT_VariableText::Provider {
  ...
};
```
