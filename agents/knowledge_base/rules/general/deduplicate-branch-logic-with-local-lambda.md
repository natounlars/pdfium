---
name: pdfium/deduplicate-branch-logic-with-local-lambda
description: When per-element processing logic is duplicated across conditional branches or forward and reverse loops, extract the shared logic into a local lambda
rubric: design
severity: nit
---

**Rule.** When per-element processing or iteration logic is repeated across
different conditional branches or traversal paths (such as forward vs. reverse
loops), extract the shared logic into a local capturing lambda rather than
duplicating the loop body. Pass any branch-specific variation as arguments to
the lambda helper.

**Why.** Duplicating loop bodies across conditional branches increases
maintenance burden and risks subtle divergence when modifying only one branch. A
local lambda cleanly encapsulates shared logic at the call site without
polluting class interfaces or file scope.

## Examples

Bad:

```cpp
if (is_rtl) {
  for (const auto& word : pdfium::Reversed(segment_words)) {
    word->fWordX = fPosX - fMinX;
    word->fWordY = fPosY - fMinY;
    fPosX += vt_->GetWordWidth(*word);
  }
} else {
  for (const auto& word : segment_words) {
    word->fWordX = fPosX - fMinX;
    word->fWordY = fPosY - fMinY;
    fPosX += vt_->GetWordWidth(*word);
  }
}
```

Good:

```cpp
auto position_word = [&fPosX, fMinX, fPosY, fMinY, this](
                         CPVT_WordInfo& word, bool is_rtl) {
  word.is_rtl = is_rtl;
  word.fWordX = fPosX - fMinX;
  word.fWordY = fPosY - fMinY;
  fPosX += vt_->GetWordWidth(word);
};

if (run.is_rtl) {
  for (const auto& word : pdfium::Reversed(run_words)) {
    position_word(*word, true);
  }
} else {
  for (const auto& word : run_words) {
    position_word(*word, false);
  }
}
```
