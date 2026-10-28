---
name: pdfium/prefer-templated-span-slicing-for-constants
description: When slicing, splitting, or prefixing spans with compile-time constants, prefer templated methods like first<N>() and subspan<Offset, N>() over runtime overloads
rubric: safety
severity: should_fix
---

**Rule.** When slicing, splitting, or extracting prefixes or suffixes of a span
(`pdfium::span` or `base::span`) with offsets or element counts known at compile
time (such as integer literals, `sizeof(...)`, or `constexpr` constants), use
the templated fixed-extent member functions (such as `span.first<N>()`,
`span.last<N>()`, `span.subspan<Offset, Count>()`, or `span.split_at<N>()`)
instead of runtime argument overloads (such as `span.first(N)` or
`span.subspan(Offset)`). Additionally, when reading consecutive fixed-size
chunks at fixed offsets, use compile-time template indexing (such as
`span.subspan<Offset, Count>()`) rather than mutating the span with
`take_first<N>()`.

**Why.** Templated span slicing overloads enforce offset and size bounds at
compile time when extents are known, eliminate runtime bounds-checking overhead,
and return fixed-extent spans (`span<T, N>`) that propagate type safety to
downstream operations. They also avoid requiring unsigned literal suffixes (such
as `9u` or `StrictNumeric<size_t>`). Sequentially mutating spans with
`take_first` loses compile-time offset context and prevents the compiler from
optimizing static bounds checks against literals.

## Examples

Bad:

```cpp
// Runtime argument overloads used with compile-time constants
auto header = data_span.first(4u);
pdfium::span<const uint8_t> tail = data_span.subspan(sizeof(Header));
CryptSha1Update(&sha, pdfium::as_byte_span("hello").first(5));

// Mutating span sequentially for consecutive fixed slices
auto chunk1 = src.take_first<4u>();
auto chunk2 = src.first<4u>();
```

Good:

```cpp
// Templated overloads enable compile-time bounds checking and fixed extents
auto header = data_span.first<4u>();
pdfium::span<const uint8_t> tail = data_span.subspan<sizeof(Header)>();
CryptSha1Update(&sha, pdfium::as_byte_span("hello").first<5u>());

// Compile-time offsets allow static validation without span mutation
auto chunk1 = src.first<4u>();
auto chunk2 = src.subspan<4u, 4u>();
```
