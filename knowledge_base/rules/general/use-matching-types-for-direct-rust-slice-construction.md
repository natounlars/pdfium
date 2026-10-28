---
name: pdfium/use-matching-types-for-direct-rust-slice-construction
description: When passing byte buffers to Rust FFI via rust::Slice, use matching uint8_t containers to enable direct single-argument construction without reinterpret_cast
rubric: readability
severity: nit
---

**Rule.** When passing contiguous byte buffers or spans to Rust FFI through
`rust::Slice` (such as `rust::Slice<const uint8_t>`), store raw byte data in
containers of matching element type (such as `std::vector<uint8_t>`,
`DataVector<uint8_t>`, or `pdfium::span<const uint8_t>`) rather than
`std::vector<char>`. Construct `rust::Slice` directly from the container or span
using single-argument construction instead of passing `(reinterpret_cast<const
uint8_t*>(vec.data()), vec.size())`.

**Why.** CXX's `rust::Slice<T>` natively constructs from standard C++ containers
and spans whose element type matches `T`. Using matching `uint8_t` containers
eliminates manual `reinterpret_cast` boilerplate, avoids passing separate
pointer and size pairs, and prevents type mismatches across the C++/Rust
boundary.

## Examples

Bad:

```cpp
std::vector<char> bytes((std::istreambuf_iterator<char>(input)),
                        (std::istreambuf_iterator<char>()));
rust::Slice<const uint8_t> slice(
    reinterpret_cast<const uint8_t*>(bytes.data()), bytes.size());
skrifa::parse_font(slice);
```

Good:

```cpp
std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)),
                           (std::istreambuf_iterator<char>()));
rust::Slice<const uint8_t> slice(bytes);
skrifa::parse_font(slice);
```
