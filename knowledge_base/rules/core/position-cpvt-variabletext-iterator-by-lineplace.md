---
name: pdfium/core/position-cpvt-variabletext-iterator-by-lineplace
description: When querying CPVT_VariableText::Iterator line properties, position the iterator explicitly with SetAt(line.lineplace) and check the boolean return value of NextWord()
rubric: correctness
severity: should_fix
---

**Rule.** When inspecting words or querying line properties using
CPVT_VariableText::Iterator, explicitly position the iterator at the intended
start location (such as SetAt(line.lineplace)) before advancing, and check the
boolean return value of advancement methods like NextWord() or NextLine() before
reading or relying on the updated word or position.

**Why.** Relative navigation methods advance from the iterator's prior position
and can cross line boundaries if not explicitly positioned. Furthermore,
navigation methods return false when advancement fails (such as reaching the end
of text), so ignoring the return value leads to operating on stale or
uninitialized word positions.

## Examples

Bad:

```cpp
float CPVT_VariableText::Iterator::GetLineCaretX(const CPVT_Line& line) {
  CPVT_WordPlace old_place = GetWordPlace();
  SetAt(line.lineplace);
  NextWord();  // Missing return value check!
  CPVT_Word first_word;
  bool is_rtl = GetWord(first_word) && first_word.is_rtl();
  SetAt(old_place);
  return is_rtl ? line.ptLine.x + line.fLineWidth : line.ptLine.x;
}
```

Good:

```cpp
float CPVT_VariableText::Iterator::GetLineCaretX(const CPVT_Line& line) {
  bool is_rtl = false;
  CPVT_WordPlace old_place = GetWordPlace();
  SetAt(line.lineplace);
  if (NextWord()) {
    CPVT_Word first_word;
    if (GetWord(first_word) && GetWordPlace().LineCmp(line.lineplace) == 0 &&
        first_word.is_rtl()) {
      is_rtl = true;
    }
  }
  SetAt(old_place);
  return is_rtl ? line.ptLine.x + line.fLineWidth : line.ptLine.x;
}
```
