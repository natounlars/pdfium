---
name: pdfium/use-accurate-terminology-in-doc-comments
description: When writing doc comments for parameter preconditions or related concepts, use precise terminology and explicitly specify exact versus minimum bounds
rubric: readability
severity: should_fix
---

**Rule.** Ensure documentation comments use precise, accurate, and consistent
terminology when distinguishing between related concepts (such as total channels
vs. color components) or stating parameter preconditions. When documenting
buffer, span, or container size constraints, explicitly specify whether the
requirement is an exact match ('must be exactly ...') or a lower bound ('must be
at least ...') rather than using ambiguous phrasing like 'must be N in size'.

**Why.** Inaccurate, circular, or ambiguous phrasing in comments (such as
conflating total image channels with color components, or leaving buffer size
constraints ambiguous) obscures parameter preconditions and misleads callers
about API constraints or valid buffer capacities.

## Examples

Bad:

```cpp
// Bad 1: Circular / confusing concept distinction
// Notice that this `component_count` is not
// equivalent to `JpxImageInfo::channels`. And the `JpxImageInfo::channels`
// must be no less than the color channel count.
void Decode(uint32_t component_count);

// Bad 2: Ambiguous buffer size precondition
// `dest_buf` must be `height` * `pitch` in size.
static int FaxG4Decode(..., pdfium::span<uint8_t> dest_buf);
```

Good:

```cpp
// Good 1: Clear explanation of distinct concepts
// Note that this `component_count` is not
// equivalent to `JpxImageInfo::channels`. The JpxImageInfo channels can
// contain extra information for rendering the image besides the color
// component information. Therefore the `JpxImageInfo::channels` must be no
// less than the component count.
void Decode(uint32_t component_count);

// Good 2: Explicit exact buffer size requirement
// `dest_buf` must be exactly `height` * `pitch` in size.
static int FaxG4Decode(..., pdfium::span<uint8_t> dest_buf);
```
