---
name: pdfium/use-equals-ascii-for-literal-comparisons
description: When comparing ByteString, WideString, or string views against ASCII literals, use EqualsASCII() or EqualsASCIINoCase() instead of C-style string comparison functions
rubric: readability
severity: nit
---

**Rule.** When comparing PDFium strings or string views (ByteString, WideString,
ByteStringView, WideStringView) against ASCII literals, use .EqualsASCII() or
.EqualsASCIINoCase() (optionally with .First(), .Last(), or .Substr()). Avoid
calling C-style string comparison functions (such as FXSYS_wcsnicmp,
FXSYS_stricmp, FXSYS_strcmp, or strncmp) on raw pointer accessors like
.unterminated_c_str() or .raw_str().

**Why.** Built-in EqualsASCII() and EqualsASCIINoCase() methods accept plain
ASCII string literals directly for both byte and wide strings without requiring
wide literal prefixes (L"..."), handle length checks safely, and avoid exposing
unterminated raw character pointers to C-style string APIs.

## Examples

Bad:

```cpp
// Bad: Calling C-style comparison functions on unterminated raw character pointers.
if (FXSYS_wcsnicmp(L"rgb(", value.unterminated_c_str(), 4) == 0 &&
    value.Back() == ')') {
  return ParseRgb(value);
}
```

Good:

```cpp
// Good: Using safe string view helpers with ASCII literal comparison.
if (value.First(4).EqualsASCIINoCase("rgb(") && value.Back() == ')') {
  return ParseRgb(value);
}
```
