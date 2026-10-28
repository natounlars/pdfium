---
name: pdfium/split-distinct-platform-and-feature-guards
description: 'When conditionally compiling declarations or definitions across platforms or feature flags, use separate #if blocks rather than combining unrelated guards with ||'
rubric: correctness
severity: should_fix
---

**Rule.** Do not combine unrelated platform and feature flags into a single
disjunctive `#if` directive (such as `#if BUILDFLAG(...) ||
defined(PDF_ENABLE_...)`). Separate each platform-specific or feature-specific
declaration and implementation into its own dedicated `#if` block.

**Why.** Combining distinct platform and feature flags under a single `#if`
condition leaks platform-specific APIs into unrelated feature configurations and
vice versa (e.g., exposing Android-only helpers on desktop builds when XFA is
enabled). Separate `#if` blocks ensure declarations and code are only compiled
when their exact platform or feature dependency is active.

## Examples

Bad:

```cpp
// Bad: Combining unrelated platform and feature flags exposes methods in unwanted configurations.
#if BUILDFLAG(IS_ANDROID) || defined(PDF_ENABLE_XFA)
static RetainPtr<CFX_Face> OpenFromStream(
    FT_Library library,
    const RetainPtr<IFX_SeekableReadStream>& font_stream,
    FT_Long face_index);
static RetainPtr<CFX_Face> OpenFromFilePath(FT_Library library,
                                            ByteStringView path,
                                            int32_t face_index);
#endif
```

Good:

```cpp
// Good: Separate #if guards for each distinct platform or feature configuration.
#if defined(PDF_ENABLE_XFA)
static RetainPtr<CFX_Face> OpenFromStream(
    FT_Library library,
    const RetainPtr<IFX_SeekableReadStream>& font_stream,
    FT_Long face_index);
#endif  // defined(PDF_ENABLE_XFA)

#if BUILDFLAG(IS_ANDROID)
static RetainPtr<CFX_Face> OpenFromFilePath(FT_Library library,
                                            ByteStringView path,
                                            int32_t face_index);
#endif  // BUILDFLAG(IS_ANDROID)
```
