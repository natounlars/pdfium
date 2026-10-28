---
name: pdfium/prefer-flat-hash-containers-over-std-unordered
description: When storing hashed elements or tracking visited objects and IDs, prefer absl::flat_hash_set or absl::flat_hash_map over std::unordered_set or std::unordered_map
rubric: safety
severity: should_fix
---

**Rule.** When choosing an associative hash container (such as for tracking
visited objects, object numbers, or unique keys), prefer absl::flat_hash_set or
absl::flat_hash_map over std::unordered_set or std::unordered_map unless
reference or iterator stability is strictly required.

**Why.** std::unordered_set and std::unordered_map are node-based containers
that allocate memory on the heap for each element, causing allocation overhead
and poor cache locality. Flat hash containers (absl::flat_hash_set and
absl::flat_hash_map) store elements in contiguous arrays, providing
significantly better cache locality and eliminating per-node heap allocations.

## Examples

Bad:

```cpp
#include <unordered_set>

std::unordered_set<uint32_t> visited_obj_nums;
```

Good:

```cpp
#include "third_party/abseil-cpp/absl/container/flat_hash_set.h"

absl::flat_hash_set<uint32_t> visited_obj_nums;
```
