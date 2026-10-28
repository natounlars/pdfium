---
name: pdfium/omit-redundant-empty-checks-before-front-or-back
description: Omit redundant IsEmpty() or GetLength() checks before ByteString, WideString, or view Front() or Back() calls when NUL is safely handled
rubric: readability
severity: should_fix
---

**Rule.** Do not add redundant IsEmpty(), empty(), or GetLength() checks before
calling Front() or Back() on ByteString, WideString, ByteStringView, or
WideStringView when subsequent logic (such as an if comparison or switch
statement) safely handles '\0' or L'\0'. In PDFium, Front() and Back() are
explicitly defined to safely return NUL on empty string or view instances.

**Why.** Unlike std::basic_string::front() and back() (which cause undefined
behavior on empty containers), PDFium's ByteString, WideString, ByteStringView,
and WideStringView accessors Front() and Back() are guaranteed to tolerate empty
objects and return '\0' or L'\0'. Guarding with IsEmpty(), !empty(), or
GetLength() > 0 introduces redundant branching, dead fallback paths, and
unnecessary boilerplate when '\0' naturally misses the match cases or falls into
a default: branch.

## Examples

Bad:

```cpp
// Redundant guard before switch:
if (!caption.IsEmpty()) {
  switch (caption.Front()) {
    case L'4':
      return CheckStyle::kCheck;
    default:
      break;
  }
}

// Redundant guard in boolean condition:
if (str.GetLength() > 0 && IsDigitSeparatorOrDecimalMark(str.Front())) {
  str.InsertAtFront(L'0');
}
if (!path.IsEmpty() && path.Back() == '/') {
  path.DeleteBack();
}
```

Good:

```cpp
// Direct switch: Front() safely returns L'\0' on empty strings
switch (caption.Front()) {
  case L'4':
    return CheckStyle::kCheck;
  default:
    break;
}

// Direct boundary checks:
if (IsDigitSeparatorOrDecimalMark(str.Front())) {
  str.InsertAtFront(L'0');
}
if (path.Back() == '/') {
  path.DeleteBack();
}
```
