---
name: pdfium/newline-after-multiline-raw-string-delimiter
description: When declaring multiline raw string literals in C++, place a newline immediately after the opening delimiter to keep all lines uniformly aligned
rubric: readability
severity: nit
---

**Rule.** When writing multiline raw string literals (`R"(...)"` or variants
like `u8R"(...)` / `LR"(...)`), place a newline immediately following the
opening delimiter `R"(` rather than placing the first line of content on the
declaration line. This ensures all lines of the string literal align
consistently.

**Why.** Placing text directly after `R"(` leaves the first line trailing on the
variable declaration line while subsequent lines start at column 0, creating
inconsistent indentation that hurts readability and makes multiline data streams
harder to edit and diff.

## Examples

Bad:

```cpp
static const char kToUnicodeCMap[] = R"(/CIDInit /ProcSet findresource begin
12 dict begin
begincmap
/CIDSystemInfo <<
/Registry (Adobe)
/Ordering (UCS)
/Supplement 0
>> def
...
endcmap
CMapName currentdict /CMap defineresource pop
end
end)";
```

Good:

```cpp
static const char kToUnicodeCMap[] = R"(
/CIDInit /ProcSet findresource begin
12 dict begin
begincmap
/CIDSystemInfo <<
/Registry (Adobe)
/Ordering (UCS)
/Supplement 0
>> def
...
endcmap
CMapName currentdict /CMap defineresource pop
end
end)";
```
