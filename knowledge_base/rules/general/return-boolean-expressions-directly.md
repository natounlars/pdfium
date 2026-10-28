---
name: pdfium/return-boolean-expressions-directly
description: When returning boolean status or values, return the boolean expression directly instead of using redundant if-return branching or ternary operators
rubric: readability
severity: nit
---

**Rule.** When returning a boolean value or status from a function or branch,
return the boolean expression directly (e.g. `return expr;` or `return !expr;`).
Do not write redundant conditional branching boilerplate—such as `if (cond) {
return true; } return false;`, `if (!cond) { return false; } return true;`, or
ternary operators like `cond ? true : false`—solely to return boolean literals.
Additionally, when propagating a boolean helper result at the end of an inner
branch, return the helper call directly rather than checking it and returning a
literal when no further statements follow in that branch.

**Why.** Directly returning boolean expressions simplifies control flow,
eliminates unnecessary conditional branching paths, avoids redundant boolean
literal boilerplate, and keeps code concise, readable, and idiomatic.

## Examples

Bad:

```cpp
// Bad: Redundant if/else branching returning boolean literals
if (cpage->InsertPageObjectAtIndex(index, std::move(page_obj_holder))) {
  return true;
}
return false;

// Bad: Redundant ternary returning boolean literals
return ValidateHeader(header) ? true : false;

// Bad: Redundant if-return wrapper inside a branch
if (pdfium::IsValueInRangeForNumericType<FX_FILESIZE>(offset)) {
  if (!cross_ref_table_->AddNormal(obj_num, gen_num, false, offset)) {
    return false;
  }
}
return true;
```

Good:

```cpp
// Good: Return boolean expression directly
return cpage->InsertPageObjectAtIndex(index, std::move(page_obj_holder));

// Good: Return boolean helper directly
return ValidateHeader(header);

// Good: Return boolean helper directly within branch
if (pdfium::IsValueInRangeForNumericType<FX_FILESIZE>(offset)) {
  return cross_ref_table_->AddNormal(obj_num, gen_num, false, offset);
}
return true;
```
