---
name: pdfium/document-intentional-priority-or-ordering-inversions
description: When comparison, matching, ranking, or fallback heuristics deliberately invert priority or ordering between different branches, add inline comments explaining the rationale for the intentional asymmetry
rubric: readability
severity: nit
---

**Rule.** When comparison, matching, ranking, or fallback heuristics
deliberately invert priority or ordering between different conditional branches
(such as primary vs. fallback paths), add inline comments explaining the
rationale for the intentional difference. Without comments, asymmetric ranking
logic appears to reviewers and future maintainers like an unintended copy-paste
error or inverted comparison bug.

**Why.** Asymmetric or inverted comparison logic across distinct branches looks
like an inadvertent ordering defect or copy-paste bug to future maintainers.
Explanatory comments document the intentional domain rationale (such as
prioritizing exact attributes over score in fallback paths) and prevent
regressions during future refactorings.

## Examples

Bad:

```cpp
if (must_match_name) {
  if (candidate_score != current_best_score) {
    return candidate_score > current_best_score;
  }
  return candidate->glyph_count_ > current_best->glyph_count_;
}

if (candidate->glyph_count_ != current_best_glyphs) {
  return candidate->glyph_count_ > current_best_glyphs;
}
return candidate_score > current_best_score;
```

Good:

```cpp
if (must_match_name) {
  // When a name match is required, prefer score over glyph count.
  if (candidate_score != current_best_score) {
    return candidate_score > current_best_score;
  }
  return candidate->glyph_count_ > current_best->glyph_count_;
}

// When a name match is not required, prefer glyph count over score to
// avoid empty boxes.
if (candidate->glyph_count_ != current_best_glyphs) {
  return candidate->glyph_count_ > current_best_glyphs;
}
return candidate_score > current_best_score;
```
