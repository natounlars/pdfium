---
name: pdfium/sync-argument-comments-with-parameter-names
description: When annotating call sites with inline /*param_name=*/ comments or renaming callee parameters, ensure argument comments match the formal parameter declaration
rubric: readability
severity: should_fix
---

**Rule.** When clarifying function arguments at call sites using inline comments
(`/*param_name=*/`), ensure the comment accurately matches the callee's formal
parameter name. When renaming function parameters or refactoring call sites,
update all corresponding inline argument comments to reflect the updated
parameter names. Do not use legacy, outdated, Hungarian-notation, or misspelled
parameter names.

**Why.** Inline parameter comments clarify positional literals (such as
booleans, integers, strings, or nullptr) for readers. Stale, legacy,
Hungarian-notation, or mismatched parameter comments contradict function
definitions, mislead readers, and defeat call-site verification.

## Examples

Bad:

```cpp
// Callee: void* FindFont(..., bool must_match_name);
// Hungarian notation / legacy name:
void* font = FindFont(weight, italic, charset, pitch_family, subst_name,
                      /*bMatchName=*/true);

// Formal parameter renamed from `continuous` to `use_continuous_formatting`:
const ByteString body =
    GenerateEditAP(font_map, iterator, offset,
                   /*continuous=*/true, /*sub_word=*/0);
```

Good:

```cpp
// Callee: void* FindFont(..., bool must_match_name);
// Comment matches current formal parameter name:
void* font = FindFont(weight, italic, charset, pitch_family, subst_name,
                      /*must_match_name=*/true);

// Renamed formal parameter comment updated:
const ByteString body =
    GenerateEditAP(font_map, iterator, offset,
                   /*use_continuous_formatting=*/true, /*sub_word=*/0);
```
