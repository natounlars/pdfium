---
name: pdfium/capacity-oriented-variable-names-for-available-bounds
description: When naming variables representing available capacity or upper bounds for pending operations, use capacity-oriented terms rather than past-tense completed action names.
rubric: readability
severity: nit
---

**Rule.** Name variables representing available capacity, buffer space, or upper
limits on pending operations using capacity-oriented terms (such as
`consumable`, `available`, or `remaining`) rather than past-tense completed
action names (such as `consumed` or `read`). Reserve past-tense completion names
strictly for quantities that have already been processed.

**Why.** Using past-tense action names for values representing permissible
capacity or uncommitted limits misleads readers into assuming the operation has
already occurred, obscuring buffer state transitions and bounds checks.

## Examples

Bad:

```cpp
// Misleading: "dwConsumed" represents available capacity before consuming.
size_t dwConsumed = m_pCodecMemory->GetSize() - dwUnconsumed;
dwBytesToFetchFromFile = pdfium::base::checked_cast<uint32_t>(
    std::min<size_t>(dwBytesToFetchFromFile, dwConsumed));
m_pCodecMemory->Consume(dwBytesToFetchFromFile);
```

Good:

```cpp
// Clear: "dwConsumable" represents available capacity for the next operation.
size_t dwConsumable = m_pCodecMemory->GetSize() - dwUnconsumed;
dwBytesToFetchFromFile = pdfium::base::checked_cast<uint32_t>(
    std::min<size_t>(dwBytesToFetchFromFile, dwConsumable));
m_pCodecMemory->Consume(dwBytesToFetchFromFile);
```
