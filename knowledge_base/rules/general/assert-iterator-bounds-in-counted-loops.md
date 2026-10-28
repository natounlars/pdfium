---
name: pdfium/assert-iterator-bounds-in-counted-loops
description: When iterating over a container in counted or chunked loops with manual iterator advancement, assert CHECK(it != container.end()) before dereferencing.
rubric: safety
severity: should_fix
---

**Rule.** When iterating over a container using a counted loop, batching helper,
or chunked iteration with manual iterator advancement (such as ++it), assert
that the iterator has not reached the end (e.g. CHECK(it != container.end()))
before dereferencing it. Do not rely solely on the outer counter or chunk size
to guarantee iterator bounds.

**Why.** When loop termination is controlled by a separate counter or chunk
limit rather than comparing against the container's end() iterator directly,
asserting iterator validity with CHECK prevents out-of-bounds dereferences if
the count and container size desynchronize.

## Examples

Bad:

```cpp
auto it = char_to_uni.begin();
while (remaining > 0) {
  uint32_t chunk_size = std::min(remaining, kMaxChunk);
  for (uint32_t i = 0; i < chunk_size; ++i) {
    AddCharcode(buffer, it->first);
    AddUnicode(buffer, it->second);
    ++it;
  }
  remaining -= chunk_size;
}
```

Good:

```cpp
auto it = char_to_uni.begin();
while (remaining > 0) {
  uint32_t chunk_size = std::min(remaining, kMaxChunk);
  for (uint32_t i = 0; i < chunk_size; ++i) {
    CHECK(it != char_to_uni.end());
    AddCharcode(buffer, it->first);
    AddUnicode(buffer, it->second);
    ++it;
  }
  remaining -= chunk_size;
}
```
