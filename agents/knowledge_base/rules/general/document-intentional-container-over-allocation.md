---
name: pdfium/document-intentional-container-over-allocation
description: When allocating containers or buffers sized beyond what subsequent processing loops consume, add an explanatory comment and a bug-tracked TODO for unconsumed data
rubric: readability
severity: should_fix
---

**Rule.** When allocating containers, buffers, or arrays with extra capacity or
dimensions beyond what subsequent loops or processing steps currently consume
(such as allocating for all stream/image components when only a subset is
rendered), document the discrepancy with an explanatory comment and include an
issue-tracked TODO for the unconsumed data or deferred handling.

**Why.** Discrepancies between allocation sizes and loop bounds look like
unintentional bugs, out-of-bounds risks, or redundant allocations. Explanatory
comments and tracked TODOs clarify that the over-allocation is intentional
future-proofing and link to the bug tracking complete feature implementation.

## Examples

Bad:

```cpp
fxcrt::spanset(dest_buf.first(image->comps[0].h * pitch), 0xff);
std::vector<uint8_t*> channel_bufs(image->numcomps);
std::vector<int> adjust_comps(image->numcomps);
for (size_t i = 0; i < component_count; ++i) {
  channel_bufs[i] = dest_buf.subspan(i).data();
}
```

Good:

```cpp
// Initialize `channel_bufs` and `adjust_comps` for all image channels.
// They store additional metadata if `image->numcomps` > `component_count`.
// Currently only the color component data is used for rendering.
// TODO(crbug.com/42270756): Make full use of the component information.
fxcrt::spanset(dest_buf.first(image->comps[0].h * pitch), 0xff);
std::vector<uint8_t*> channel_bufs(image->numcomps);
std::vector<int> adjust_comps(image->numcomps);
for (size_t i = 0; i < component_count; ++i) {
  channel_bufs[i] = dest_buf.subspan(i).data();
}
```
