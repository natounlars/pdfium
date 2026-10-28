---
name: pdfium/use-absl-cleanup-for-scope-exit
description: When performing scope-exit cleanup or state restoration across multiple return paths, use absl::Cleanup and initialize saved state within its capture list
rubric: readability
severity: should_fix
---

**Rule.** Use `absl::Cleanup` (from `#include
"third_party/abseil-cpp/absl/cleanup/cleanup.h"`) or `base::ScopedClosureRunner`
/ `ScopedSetReset` to manage scope-exit tasks, temporary state restoration, or
resource resets immediately upon modifying state rather than performing manual
cleanup before return statements. Additionally, when saving state used
exclusively within the cleanup lambda, capture and initialize the value directly
using lambda init-capture (e.g., `[this, old_place = GetWordPlace()]`) rather
than declaring temporary local variables in the enclosing scope.

**Why.** Manual cleanup and state restoration before `return` statements is
error-prone and easily bypassed on early returns or refactorings;
`absl::Cleanup` guarantees execution on scope exit regardless of control flow.
Declaring temporary state in the enclosing scope needlessly extends variable
lifetime and pollutes outer scope, whereas lambda init-capture encapsulates
cleanup state and avoids accidental reuse.

## Examples

Bad:

```cpp
// Bad: Manual cleanup before return statements.
CPVT_WordPlace old_place = GetWordPlace();
SetAt(line.lineplace);
CPVT_Word first_word;
if (GetWord(first_word) && first_word.is_rtl()) {
  is_rtl = true;
}
SetAt(old_place);
return is_rtl ? line.ptLine.x + line.fLineWidth : line.ptLine.x;

// Bad: Declaring outer local variables exclusively used by the scope guard.
CPVT_WordPlace old_place = GetWordPlace();
absl::Cleanup scoped_set_at = [this, old_place] { SetAt(old_place); };
```

Good:

```cpp
// Good: RAII cleanup with lambda init-capture for saved state.
absl::Cleanup scoped_set_at = [this, old_place = GetWordPlace()] {
  SetAt(old_place);
};
SetAt(line.lineplace);
CPVT_Word first_word;
bool is_rtl = GetWord(first_word) && first_word.is_rtl();
return is_rtl ? line.ptLine.x + line.fLineWidth : line.ptLine.x;
```
