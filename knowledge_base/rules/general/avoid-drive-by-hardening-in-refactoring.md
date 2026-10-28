---
name: pdfium/avoid-drive-by-hardening-in-refactoring
description: When performing mechanical refactorings or type migrations, do not introduce drive-by defensive checks or hardening branches that alter existing control flow
rubric: change_scope
severity: should_fix
---

**Rule.** Do not introduce opportunistic defensive checks or hardening branches
into mechanical refactoring or type-migration changes. Preserve the existing
control flow and error-handling assumptions; make hardening, null-checking, or
error-recovery changes in dedicated, deliberate commits.

**Why.** Adding drive-by defensive checks during refactoring changes execution
behavior, obscures whether a branch is reachable or dead, and distracts
reviewers from verifying the correctness of the migration. Hardening and
error-handling adjustments should be evaluated and tested on their own merits.

## Examples

Bad:

```cpp
// In a refactoring migrating to v8::Local without existing null/empty checks:
v8::Local<v8::Value> hValue;
if (exec_result.value && !exec_result.value->IsEmpty()) {
  hValue = v8::Local<v8::Value>::New(pIsolate, *exec_result.value);
}
```

Good:

```cpp
// Preserve existing control flow and assumptions during mechanical refactoring:
v8::Local<v8::Value> value =
    v8::Local<v8::Value>::New(isolate, *exec_result.value);
```
