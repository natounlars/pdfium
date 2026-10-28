---
name: pdfium/avoid-return-true-on-unhandled-states
description: When writing boolean functions branching on variant or object states, do not fall through to return true; return false or assert valid states with CHECK.
rubric: correctness
severity: should_fix
---

**Rule.** In functions returning a bool success status that branch on state
checks (such as std::holds_alternative or Is*() state predicates), do not fall
through to return true; when unhandled or uninitialized states (such as
std::monostate) exist. Explicitly return false on failure or unhandled states,
or enforce class invariants and preconditions using CHECK() or DCHECK() when
unexpected states are unreachable.

**Why.** Falling through to return true falsely signals success to callers when
no operation was performed, hiding uninitialized state errors or failing to
execute data transfers. Explicitly returning false or enforcing preconditions
with CHECK() ensures unexpected states are either handled or caught immediately.

## Examples

Bad:

```cpp
bool Stream::ReadData(size_t offset, uint8_t* buf, size_t size) const {
  if (IsFileBased()) {
    return std::get<FileStream>(m_Data).file->ReadBlockAtOffset(buf, offset, size);
  }
  if (IsMemoryBased()) {
    memcpy(buf, std::get<MemoryStream>(m_Data).buffer.data() + offset, size);
  }
  return true;  // Bug: returns true even if m_Data holds monostate / invalid state.
}
```

Good:

```cpp
bool Stream::ReadData(size_t offset, uint8_t* buf, size_t size) const {
  if (IsFileBased()) {
    return std::get<FileStream>(m_Data).file->ReadBlockAtOffset(buf, offset, size);
  }
  if (IsMemoryBased()) {
    memcpy(buf, std::get<MemoryStream>(m_Data).buffer.data() + offset, size);
    return true;
  }
  return false;  // Explicitly return false on unhandled state, or assert with CHECK().
}
```
