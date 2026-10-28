---
name: pdfium/avoid-cpp-keywords-as-identifiers
description: When naming variables, parameters, or members, avoid C++ keywords or contextual keywords like module; choose descriptive identifiers matching their role
rubric: readability
severity: nit
---

**Rule.** Do not use C++ keywords or C++20 contextual keywords (such as
`module`, `concept`, `requires`, `import`, or `export`) as variable, parameter,
or member names. Choose descriptive identifiers that reflect the type,
interface, or concrete role of the object (e.g., `decoder` for
`ProgressiveDecoderIface*`).

**Why.** C++20 introduced contextual keywords that can cause syntactic
confusion, risk conflicts with future language features or toolchains, and make
identifier roles ambiguous. Using specific names based on the object's concrete
type or role improves code clarity.

## Examples

Bad:

```cpp
bool ReadMoreData(ProgressiveDecoderIface* module,
                  ProgressiveDecoderIface::Context* context,
                  FXCODEC_STATUS* err_status);
```

Good:

```cpp
bool ReadMoreData(ProgressiveDecoderIface* decoder,
                  ProgressiveDecoderIface::Context* context,
                  FXCODEC_STATUS* err_status);
```
