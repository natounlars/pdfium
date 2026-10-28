---
name: pdfium/provide-setters-for-mutable-fields
description: When modifying individual fields of an existing object, provide dedicated setter methods instead of reconstructing the entire object via its constructor
rubric: design
severity: should_fix
---

**Rule.** Provide dedicated setter methods on a class for mutable fields rather
than forcing callers to reconstruct a whole new instance passing all existing
properties to a multi-parameter constructor just to update a single value.

**Why.** Reconstructing an entire object via a multi-parameter constructor to
modify a single field is verbose, error-prone when passing many fields, and
creates unnecessary temporary object construction. Explicit setter methods
simplify call sites and clearly communicate incremental state updates.

## Examples

Bad:

```cpp
if (vt_iterator_->GetWord(word)) {
  word = CPVT_Word(word.word(), word.charset(), word.word_place(),
                   edit_->VTToEdit(word.pt()), word.ascent(), word.descent(),
                   word.width(), word.font_index(), word.font_size());
  return true;
}
```

Good:

```cpp
if (vt_iterator_->GetWord(word)) {
  word.set_pt(edit_->VTToEdit(word.pt()));
  return true;
}
```
