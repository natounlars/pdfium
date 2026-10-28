---
name: pdfium/decrement-stack-cursor-before-access
description: When popping or stepping backward in an index-tracked stack or buffer, decrement the cursor index before accessing the element rather than indexing with cursor minus one
rubric: readability
severity: nit
---

**Rule.** When popping or stepping backward in an index-tracked stack or cursor
buffer, decrement the cursor position before accessing the element (e.g. `--pos;
auto& item = stack[pos];`) rather than accessing at `pos - 1` and decrementing
afterward.

**Why.** Decrementing the position index first avoids offset arithmetic (`index
- 1`) and ensures the cursor is updated to point directly to the active element
before it is retrieved or modified.

## Examples

Bad:

```cpp
// Accessing element at offset pos - 1 before decrementing.
auto& item = undo_stack_[cur_pos_ - 1];
--cur_pos_;
item->Undo();
```

Good:

```cpp
// Decrementing cursor first so it points directly to the active element.
--cur_pos_;
auto& item = undo_stack_[cur_pos_];
item->Undo();
```
