---
name: pdfium/preserve-defensive-checks-when-refactoring
description: When refactoring code, extracting shared helpers, or rewriting call arguments, preserve existing defensive guards and null-pointer checks rather than omitting them
rubric: correctness
severity: should_fix
---

**Rule.** When refactoring code, consolidating logic into shared helper
functions, or rewriting call arguments and downcast expressions (e.g.,
Helper(ptr->Method())), preserve existing defensive guards and null-pointer
checks (such as if (!ptr) or ptr && ...). Do not drop defensive checks during
refactoring; defer the removal of suspected redundant checks to a separate,
dedicated CL with appropriate test coverage.

**Why.** Dropping defensive guards or null checks while extracting helpers or
rewriting call arguments risks introducing null-pointer dereferences, crashes,
and subtle behavioral regressions. Keeping refactorings behaviorally neutral
ensures changes are safe and reviewable, allowing any intentional check removals
to be evaluated independently.

## Examples

Bad:

```cpp
// Consolidated helper dropped the caller's null check.
RetainPtr<CFX_Face> CFX_Face::Open(FT_Library library,
                                   const FT_Open_Args* args,
                                   FT_Long face_index) {
  FXFT_FaceRec* rec = nullptr;
  if (FT_Open_Face(library, args, face_index, &rec) != 0) {
    return nullptr;
  }
  return pdfium::MakeRetain<CFX_Face>(rec);
}

// Dropped preceding null-check when refactoring call argument.
if (pScriptContext->QueryVariableValue(
        CXFA_Script::FromNode(pScriptObject->AsNode()), szPropName,
        &pValue)) {
  return true;
}
```

Good:

```cpp
// Preserves defensive null check when extracting helper.
RetainPtr<CFX_Face> CFX_Face::Open(FT_Library library,
                                   const FT_Open_Args* args,
                                   FT_Long face_index) {
  if (!library) {
    return nullptr;
  }
  FXFT_FaceRec* rec = nullptr;
  if (FT_Open_Face(library, args, face_index, &rec) != 0) {
    return nullptr;
  }
  return pdfium::MakeRetain<CFX_Face>(rec);
}

// Preserves preceding null-check before dereferencing pScriptObject.
if (pScriptObject && pScriptContext->QueryVariableValue(
                         CXFA_Script::FromNode(pScriptObject->AsNode()),
                         szPropName, &pValue)) {
  return true;
}
```
