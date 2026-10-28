---
name: pdfium/mirror-structure-in-paired-functions
description: When implementing paired or complementary functions like Undo/Redo or Push/Pop, keep statement structure symmetrical rather than embedding side-effect expressions in one counterpart
rubric: readability
severity: nit
---

**Rule.** Keep paired or complementary functions (such as `Undo()` and `Redo()`,
`Push()` and `Pop()`, or `Read()` and `Write()`) structurally symmetrical. When
one function separates element retrieval and index adjustment into distinct
sequential statements, mirror that structure in its counterpart rather than
embedding post-increment or post-decrement side effects inside index
expressions.

**Why.** Maintaining symmetrical statement structure across paired functions
makes differences, boundary conditions, and state transitions easy to audit and
compare. Mixing explicit multi-statement sequences in one function with
condensed, embedded side-effect expressions in the other obscures parallel logic
and increases the risk of off-by-one errors.

## Examples

Bad:

```cpp
// In Undo():
--cur_undo_pos_;
std::unique_ptr<UndoItemIface>& item = undo_item_stack_[cur_undo_pos_];
item->Undo();

// In Redo():
std::unique_ptr<UndoItemIface>& item = undo_item_stack_[cur_undo_pos_++];
item->Redo();
```

Good:

```cpp
// In Undo():
--cur_undo_pos_;
std::unique_ptr<UndoItemIface>& item = undo_item_stack_[cur_undo_pos_];
item->Undo();

// In Redo():
std::unique_ptr<UndoItemIface>& item = undo_item_stack_[cur_undo_pos_];
++cur_undo_pos_;
item->Redo();
```
