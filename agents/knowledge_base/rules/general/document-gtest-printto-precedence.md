---
name: pdfium/document-gtest-printto-precedence
description: When declaring a GoogleTest PrintTo() printer for a container-like type with operator<<, document that PrintTo() overrides GoogleTest's default container printing
rubric: readability
severity: nit
---

**Rule.** When declaring or defining a GoogleTest PrintTo() printer function for
a container-like type (such as ByteString or WideString exposing begin() and
end()) that already defines operator<<, document in a comment why PrintTo() is
necessary. Explain that GoogleTest's default container printer inspects
iterators and ignores operator<< unless explicitly overridden by PrintTo().

**Why.** GoogleTest value printers prioritize container detection (types with
begin() and end()) over stream insertion (operator<<), formatting container-like
classes element-by-element unless PrintTo() is explicitly provided. Documenting
this behavior explains the necessity of the seemingly redundant declaration and
prevents maintainers and reviewers from mistakenly questioning or removing it.

## Examples

Bad:

```cpp
// Declared here for gtest test targets.
void PrintTo(const ByteString& str, std::ostream* os);

// Declared here for gtest test targets.
void PrintTo(const WideString& str, std::ostream* os);
```

Good:

```cpp
// GoogleTest defaults to container element-by-element printing for types
// with begin()/end(), ignoring operator<< unless PrintTo() is defined.
void PrintTo(const ByteString& str, std::ostream* os);

// Note: gtest needs PrintTo() because WideString exposes container methods (begin/end),
// which causes gtest's container printer to take precedence over operator<<.
void PrintTo(const WideString& str, std::ostream* os);
```
