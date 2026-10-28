---
name: pdfium/name-saved-stream-position-for-rollback
description: When saving stream or buffer positions for rewinding or error rollback, name variables descriptively (e.g., original_position or saved_position) rather than ambiguous markers
rubric: readability
severity: nit
---

**Rule.** When storing a stream or buffer position to rewind or roll back upon
read failure or incomplete parsing, name the variable descriptively (e.g.
`original_position`, `saved_position`, or `saved_offset`) rather than using
vague or ambiguous identifiers like `read_marker` or `marker`.

**Why.** Explicit names like `original_position` or `saved_position` make the
rollback and rewind intent immediately clear when handling read errors or
backtracking, whereas generic markers obscure whether the variable tracks a
checkpoint, limit, or rollback target.

## Examples

Bad:

```cpp
size_t read_marker = input_buffer_->GetPosition();
size_t read = input_buffer_->ReadBlock(buf.data(), buf.size());
if (read < buf.size()) {
  input_buffer_->Seek(read_marker);
  return false;
}
```

Good:

```cpp
size_t original_position = input_buffer_->GetPosition();
size_t read = input_buffer_->ReadBlock(buf.data(), buf.size());
if (read < buf.size()) {
  input_buffer_->Seek(original_position);
  return false;
}
```
