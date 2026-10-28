---
name: pdfium/core/use-cfx-fontmapper-maketag-for-font-tags
description: When handling 4-character OpenType/TrueType font tags, use predefined constants like SystemFontInfoIface::kTableNAME or CFX_FontMapper::MakeTag() instead of manual byte comparisons
rubric: readability
severity: should_fix
---

**Rule.** When referencing, constructing, or comparing 4-character OpenType or
TrueType font header and table tags (such as 'OTTO', 'ttcf', 'name', or 'GSUB'):
1. Use existing predefined table tag constants (e.g., `SystemFontInfoIface::kTableNAME`, `SystemFontInfoIface::kTableTTCF`) directly when querying standard font tables, rather than recomputing tags with `CFX_FontMapper::MakeTag()` or declaring redundant local variables.
2. For tags without predefined constants or when identifying tags in byte streams, parse 4-byte tags using `fxcrt::GetUInt32MSBFirst()` and compare against `CFX_FontMapper::MakeTag()` instead of performing manual byte-by-byte comparisons or raw magic numbers.

**Why.** Reusing canonical predefined constants avoids redundant recalculations
and ensures consistent font table identification across font mapping and
platform backends. For custom or stream-parsed font tags,
`CFX_FontMapper::MakeTag()` provides a centralized, constexpr helper for 32-bit
big-endian tag construction that, paired with `fxcrt::GetUInt32MSBFirst()`,
prevents error-prone manual byte indexing and magic numbers.

## Examples

Bad:

```cpp
// Bad: Manual byte indexing for tag comparison
bool is_opentype = (stream_span.size() >= 4 &&
                    stream_span[0] == 'O' && stream_span[1] == 'T' &&
                    stream_span[2] == 'T' && stream_span[3] == 'O');

// Bad: Recomputing standard table tags instead of using constants
uint32_t name_tag = CFX_FontMapper::MakeTag('n', 'a', 'm', 'e');
auto loc = FindFontTableLocation(tables.span(), name_tag);
```

Good:

```cpp
// Good: Parse 32-bit tag and compare against MakeTag()
bool is_opentype = false;
if (stream_span.size() >= 4) {
  uint32_t tag = fxcrt::GetUInt32MSBFirst(stream_span.first<4>());
  is_opentype = (tag == CFX_FontMapper::MakeTag('O', 'T', 'T', 'O'));
}

// Good: Use canonical predefined table constant directly
auto loc = FindFontTableLocation(tables.span(),
                                 SystemFontInfoIface::kTableNAME);
```
