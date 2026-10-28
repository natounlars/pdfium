---
name: pdfium/document-omitted-fields-in-multi-pass-buffer-init
description: When populating structured data or pixel buffers across multiple passes where channels or fields are omitted, document where they were initialized in comments
rubric: readability
severity: should_fix
---

**Rule.** When populating or copying structured data, pixel buffers, or
multi-field records across multiple passes where specific channels or fields
(such as an alpha channel or header tag) are intentionally omitted because they
were initialized in an earlier pass or branch, add an explanatory comment
stating where and how they were set.

**Why.** In multi-pass buffer initialization or structured data copies, omitting
fields in subsequent passes can appear as uninitialized memory hazards,
accidental omissions, or logic bugs to reviewers and maintainers. An explicit
comment clarifying prior initialization prevents confusion and avoids mistaken
refactorings.

## Examples

Bad:

```cpp
for (auto [src, dest] : fxcrt::Zip(src_span, dest_span)) {
  const FX_BGR_STRUCT<uint8_t> bgr = src;
  dest.blue = bgr.blue;
  dest.green = bgr.green;
  dest.red = bgr.red;
}
```

Good:

```cpp
for (auto [src, dest] : fxcrt::Zip(src_span, dest_span)) {
  const FX_BGR_STRUCT<uint8_t> bgr = src;
  dest.blue = bgr.blue;
  dest.green = bgr.green;
  dest.red = bgr.red;
  // Mask alpha channel previously set above.
}
```
