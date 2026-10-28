---
name: pdfium/use-fxallocallocator-for-inlined-vector
description: When instantiating absl::InlinedVector for numeric, enum, or data types, specify FxAllocAllocator<T> as the allocator template argument so heap spills route to PartitionAlloc
rubric: readability
severity: should_fix
---

**Rule.** When instantiating `absl::InlinedVector` for arithmetic, enum, or data
types, pass `FxAllocAllocator<T>` as the third template parameter
(`absl::InlinedVector<T, N, FxAllocAllocator<T>>`). This ensures dynamic
allocations spilling beyond the inlined capacity route through PDFium's
PartitionAlloc data partition (matching `DataVector<T>`).

**Why.** By default, `absl::InlinedVector` falls back to `std::allocator<T>`,
which allocates from the general heap rather than PDFium's PartitionAlloc.
Routing heap spills through `FxAllocAllocator<T>` maintains partition isolation
and enforces PDFium's safe out-of-memory handling policies.

## Examples

Bad:

```cpp
#include "third_party/abseil-cpp/absl/container/inlined_vector.h"

// BAD: Omitting FxAllocAllocator causes heap spills to use std::allocator.
absl::InlinedVector<uint32_t, 32> int_buf(m_nInputs * 2);
```

Good:

```cpp
#include "core/fxcrt/fx_memory_wrappers.h"
#include "third_party/abseil-cpp/absl/container/inlined_vector.h"

// GOOD: Routes dynamic heap allocations through PartitionAlloc.
absl::InlinedVector<uint32_t, 32, FxAllocAllocator<uint32_t>> int_buf(
    m_nInputs * 2);
```
