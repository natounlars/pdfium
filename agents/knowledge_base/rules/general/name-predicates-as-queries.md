---
name: pdfium/name-predicates-as-queries
description: Name non-mutating boolean predicates as queries (`Is`, `Has`, `Should`, `Can`) returning true on match, and use imperative verbs for mutating operations
rubric: readability
severity: should_fix
---

**Rule.** Name non-mutating predicate functions and methods as boolean queries
(e.g., `Is...()`, `Has...()`, `Should...()`, `Can...()`, `Needs...()`) rather
than imperative action verbs, and ensure predicates return `true` when the
tested condition is satisfied. Conversely, do not perform mutating side effects
(modifying arguments or object state) inside query-named functions; rename
mutating operations using imperative verbs (e.g., `Prune...()`, `Update...()`,
`Remove...()`, `Process...()`) or separate decision queries from mutating
actions.

**Why.** Function names phrased as queries imply logical constness and signal a
read-only check. Mutating arguments or object state inside query-named functions
causes surprising side effects and obscures state transitions. Conversely,
naming read-only predicates with imperative verbs falsely implies mutation, and
inverted boolean return polarities make call-site condition checks unintuitive
and error-prone.

## Examples

Bad:

```cpp
// Bad: non-mutating predicate uses imperative verb and inverted return value.
bool CPDF_TextPage::RemoveSpaceAtLineEnd(const CPDF_TextObject* text_obj) {
  if (text_obj->CountItems() == 1 &&
      text_obj->GetItemInfo(0).char_code_ == 32 &&
      fabs(text_obj->GetRect().Width()) < kSizeEpsilon) {
    return false;
  }
  return true;
}

// Bad: query-named function has mutating side effects on arguments/state.
bool ShouldPruneField(CPDF_Dictionary* field,
                      const std::set<const CPDF_Dictionary*>& widget_annots,
                      std::set<const CPDF_Dictionary*>* visited_fields) {
  visited_fields->insert(field);
  field->RemoveFor("Kids");
  return widget_annots.empty();
}
```

Good:

```cpp
// Good: query name with positive polarity for read-only predicate.
bool CPDF_TextPage::IsZeroWidthSpace(const CPDF_TextObject* text_obj) {
  return text_obj->CountItems() == 1 &&
         text_obj->GetItemInfo(0).char_code_ == 32 &&
         fabs(text_obj->GetRect().Width()) < kSizeEpsilon;
}

// Good: imperative verb for mutating action, or separate query from mutation.
bool PruneFieldKids(CPDF_Dictionary* field,
                    const std::set<const CPDF_Dictionary*>& widget_annots,
                    std::set<const CPDF_Dictionary*>* visited_fields) {
  visited_fields->insert(field);
  field->RemoveFor("Kids");
  return widget_annots.empty();
}
```
