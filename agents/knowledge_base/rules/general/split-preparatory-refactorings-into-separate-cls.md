---
name: pdfium/split-preparatory-refactorings-into-separate-cls
description: When introducing API changes, bug fixes, or new features, split preparatory mechanical refactorings like const-qualification into dedicated preceding CLs
rubric: change_scope
severity: should_fix
---

**Rule.** Split preparatory refactorings and cleanups—such as mechanical
const-qualification updates, type migrations, or helper extractions—into
dedicated preceding CLs before introducing API replacements, bug fixes, or
behavioral changes. Do not mix large-scale mechanical code changes with
functional modifications in a single CL.

**Why.** Mixing mechanical refactorings with behavioral changes bloats diffs and
obscures functional edits, making reviews difficult and increasing the risk of
subtle regressions and unintended side effects.

## Examples

Bad:

```cpp
// BAD: Mixing caller const-qualification refactoring with API method replacement in a single CL:
-CPDF_Dictionary* GetConfig(CPDF_Document* pDoc, const CPDF_Dictionary* pOCGDict);
+const CPDF_Dictionary* GetConfig(CPDF_Document* pDoc, const CPDF_Dictionary* pOCGDict);
...
-CPDF_Dictionary* pFind = pConfigs->GetDictAt(i);
+const CPDF_Dictionary* pFind = pConfigs->GetDictAt(i);
...
-pConfigs->GetDictAt(i);
+pConfigs->GetMutableDictAt(i);
```

Good:

```cpp
// GOOD: Split into two focused, isolated changes:
// CL 1 (preceding): Standalone mechanical refactoring to const-qualify getters, return types, and local pointers.
// CL 2 (subsequent): Migrate mutating call sites to GetMutableDictAt() and implement the behavioral update.
```
