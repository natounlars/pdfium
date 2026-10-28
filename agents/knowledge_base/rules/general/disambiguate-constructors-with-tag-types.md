---
name: pdfium/disambiguate-constructors-with-tag-types
description: When constructor overloads take similar types but produce different semantics or representations, disambiguate them using an explicit enum or tag parameter
rubric: readability
severity: nit
---

**Rule.** When constructor overloads accept similar or convertible types (such
as `ByteString` vs. `pdfium::span<const uint8_t>`) but produce different
internal representations or formatting (such as hex vs. plain text),
disambiguate the constructor with an explicit tag parameter (such as a dedicated
`enum class` or tag struct). Do not rely solely on parameter type differences
when callers cannot tell the semantic distinction from argument types alone.

**Why.** Overloading constructors solely on similar buffer or container types
when they have different semantic behavior obscures caller intent and leads to
subtle bugs at call sites. Passing an explicit enum tag makes the desired
behavior obvious to readers and callers.

## Examples

Bad:

```cpp
// Ambiguous: ByteString and span<const uint8_t> constructors have divergent semantics.
CPDF_String(WeakPtr<ByteStringPool> pool, const ByteString& str);
CPDF_String(WeakPtr<ByteStringPool> pool, pdfium::span<const uint8_t> data);
```

Good:

```cpp
enum class DataType { kIsHex };

// Explicit tag parameter makes hex representation clear at call sites.
CPDF_String(WeakPtr<ByteStringPool> pool, const ByteString& str);
CPDF_String(WeakPtr<ByteStringPool> pool,
            pdfium::span<const uint8_t> data,
            DataType is_hex);
```
