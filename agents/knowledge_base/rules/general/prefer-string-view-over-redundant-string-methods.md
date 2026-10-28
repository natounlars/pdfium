---
name: pdfium/prefer-string-view-over-redundant-string-methods
description: When designing read-only string query or lookup APIs, take ByteStringView or WideStringView alone instead of adding redundant ByteString or WideString method variants
rubric: design
severity: should_fix
---

**Rule.** Do not introduce redundant method overloads or variants (such as
`FooForString(const ByteString&)` or `Foo(const ByteString&)`) alongside
read-only string view APIs (`Foo(ByteStringView)` or `Foo(WideStringView)`).
Rely on the string view method alone, and have callers holding owned
`ByteString` or `WideString` objects pass `.AsStringView()` instead.

**Why.** Taking `ByteStringView` or `WideStringView` provides non-allocating,
read-only string access without copying. Adding dedicated methods or overloads
for owned string types needlessly bloats class interfaces when callers can
explicitly convert via `.AsStringView()`.

## Examples

Bad:

```cpp
// Bad: Adding dedicated overloads or variants for owned string types
bool KeyExist(ByteStringView key) const;
bool KeyExistForString(const ByteString& key) const;

RetainPtr<CPDF_Object> GetObjectFor(ByteStringView key) const;
RetainPtr<CPDF_Object> GetObjectFor(const ByteString& key) const;
```

Good:

```cpp
// Good: Provide only the string view API
bool KeyExist(ByteStringView key) const;
RetainPtr<CPDF_Object> GetObjectFor(ByteStringView key) const;

// Callers holding ByteString pass .AsStringView():
ByteString key_str = "Type";
if (dict->KeyExist(key_str.AsStringView())) {
  auto obj = dict->GetObjectFor(key_str.AsStringView());
}
```
