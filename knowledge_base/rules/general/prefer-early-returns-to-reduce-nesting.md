---
name: pdfium/prefer-early-returns-to-reduce-nesting
description: Prefer early returns or continue guards over nested conditionals to flatten control flow, and combine null checks with subsequent state predicates into compound guards
rubric: readability
severity: should_fix
---

**Rule.** Prefer early returns (guard clauses) and loop continue or break
statements over wrapping function or loop bodies in nested if statements or
if/else blocks. Invert conditions upfront to handle preconditions, invalid
states, base/null/empty checks (such as `!ptr`, `empty()`, `has_value()`,
`IsNull()`, or `IsValid()`), and error conditions early. Keep the primary
execution path unindented at the top level rather than wrapping the happy path
inside an if block with a trailing fallback return. Do not use an else block
after an if branch that unconditionally exits control flow (`return`,
`continue`, or `break`). Avoid nesting fallback computations inside negative
condition checks (`if (!result) { ... } return result;`). In loops, return
directly from failure detection sites or use `continue` before heavy setup
instead of breaking out solely to mutate status codes post-loop, asserting
expected postcondition invariants (such as `CHECK_EQ` or `DCHECK_EQ`)
unconditionally after the loop. Additionally, when performing validation on the
same object, combine null checks and subsequent predicate or state checks into a
single compound early-return guard (e.g. `if (!ptr || ptr->IsCondition()) {
return; }`) using short-circuit evaluation instead of splitting them across
disjoint if statements. Additionally, when a complex sub-operation involves
deeply nested checks within a longer routine, extract it into a dedicated helper
function with early returns.

**Why.** Early returns and continue guards flatten control flow, eliminate deep
nesting and unnecessary indentation, avoid premature intermediate allocations or
setup, and keep the primary execution path clean and readable. Consolidating
null validation and immediate predicate bailouts into a compound condition
leverages short-circuit evaluation, eliminates redundant intermediate
statements, and prevents confusion over whether the pointer remains valid across
disjoint checks. Returning early on loop failure allows postcondition invariants
to be asserted cleanly, while extracting complex nested sub-operations into
dedicated helper functions isolates distinct responsibilities.

## Examples

Bad:

```cpp
// Variant 1: Wrapping happy path in if block with trailing fallback return
const CPDF_Array* array = obj->AsArray();
if (array) {
  return IsValidViewerPreferencesArray(array);
}
return true;

// Variant 2: Deeply nested preconditions/lookups instead of guard clauses
RetainPtr<const CPDF_Dictionary> dict = image->GetDict();
if (dict) {
  RetainPtr<const CPDF_Stream> mask = dict->GetStreamFor("Mask");
  if (mask) {
    image_obj->SetMaskSize(mask->GetSize());
  }
}

// Variant 3: Splitting null check and predicate bailout into disjoint if blocks
if (!image) {
  return;
}
auto* doc = image->GetDocument();
if (image->IsMask()) {
  return;
}

// Variant 4: Breaking out of loop to fix up status post-loop
while (status_ == FXCODEC_STATUS::kDecodeToBeContinued) {
  if (input_size == 0) {
    break;
  }
  // ...
}
if (status_ == FXCODEC_STATUS::kDecodeToBeContinued) {
  status_ = FXCODEC_STATUS::kError;
}
return status_;
```

Good:

```cpp
// Variant 1: Inverted guard clause for base/null check
const CPDF_Array* array = obj->AsArray();
if (!array) {
  return true;
}
return IsValidViewerPreferencesArray(array);

// Variant 2: Guard clauses flatten nesting
RetainPtr<const CPDF_Dictionary> dict = image->GetDict();
if (!dict) {
  return;
}
RetainPtr<const CPDF_Stream> mask = dict->GetStreamFor("Mask");
if (!mask) {
  return;
}
image_obj->SetMaskSize(mask->GetSize());

// Variant 3: Compound guard combining null check and predicate bailout
if (!image || image->IsMask()) {
  return;
}
auto* doc = image->GetDocument();

// Variant 4: Early return in loop with post-loop invariant assertion
while (status_ == FXCODEC_STATUS::kDecodeToBeContinued) {
  if (input_size == 0) {
    CleanupResources();
    status_ = FXCODEC_STATUS::kError;
    return status_;
  }
  // ...
}
CHECK_EQ(status_, FXCODEC_STATUS::kDecodeFinished);
return status_;
```
