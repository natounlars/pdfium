---
name: pdfium/include-parameter-names-in-declarations
description: Include descriptive parameter names in declarations matching definitions and overloads, and avoid cryptic third-party identifiers in wrapper APIs
rubric: readability
severity: should_fix
---

**Rule.** Always include descriptive parameter names in function, method, and
constructor declarations in header files (.h) rather than omitting them. Ensure
parameter names match identically between header declarations and source
definitions (.cc/.cpp), including when disambiguating parameters (e.g., adding
`_in` suffixes). Keep parameter names consistent across related overloads and
constructors for arguments fulfilling the same conceptual role (e.g., choosing
either `size` or `len` consistently). Additionally, when defining wrapper
functions or internal APIs interfacing with third-party libraries (e.g.,
`CJPX_Decoder`, `CJPEG_Decoder`), use descriptive, codebase-consistent parameter
names (such as `resolution_levels_to_skip`) instead of inheriting cryptic or
abbreviated upstream identifiers (such as `reduce`).

**Why.** Omitting parameter names or using mismatched names between header
declarations and source definitions obscures argument roles for callers,
confuses code readers, impairs IDE tooltips, and triggers static analysis
warnings (e.g., clang-tidy
`readability-inconsistent-declaration-parameter-name`). Cryptic or abbreviated
parameter names inherited from external C libraries reduce readability and
create ambiguity across call sites, whereas consistent, descriptive naming
ensures APIs remain self-documenting and uniform across the codebase.

## Examples

Bad:

```cpp
// 1. Unnamed parameters in header (.h):
void SetDimensions(int, int);

// 2. Mismatched parameter names between header (.h) and source (.cpp):
// In header (.h):
bool ComposeToInternal(CJBig2_Image* pDst, int64_t x, int64_t y);
// In source (.cpp):
bool CJBig2_Image::ComposeToInternal(CJBig2_Image* pDst,
                                     int64_t x_in,
                                     int64_t y_in) { ... }

// 3. Inconsistent parameter naming across overloads:
constexpr SpanView(const CharType* ptr, size_t len);
constexpr SpanView(const UnsignedType* ptr, size_t size);

// 4. Cryptic third-party identifier in wrapper API:
static std::unique_ptr<CJPX_Decoder> Create(
    pdfium::span<const uint8_t> src_span,
    ColorSpaceOption option,
    uint8_t reduce);
```

Good:

```cpp
// 1. Named parameters in header (.h):
void SetDimensions(int width, int height);

// 2. Matching parameter names between header (.h) and source (.cpp):
// In header (.h):
bool ComposeToInternal(CJBig2_Image* pDst, int64_t x_in, int64_t y_in);
// In source (.cpp):
bool CJBig2_Image::ComposeToInternal(CJBig2_Image* pDst,
                                     int64_t x_in,
                                     int64_t y_in) { ... }

// 3. Consistent parameter naming across overloads:
constexpr SpanView(const CharType* ptr, size_t size);
constexpr SpanView(const UnsignedType* ptr, size_t size);

// 4. Descriptive parameter name matching codebase terminology:
static std::unique_ptr<CJPX_Decoder> Create(
    pdfium::span<const uint8_t> src_span,
    ColorSpaceOption option,
    uint8_t resolution_levels_to_skip);
```
