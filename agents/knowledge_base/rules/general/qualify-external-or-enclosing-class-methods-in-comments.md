---
name: pdfium/qualify-external-or-enclosing-class-methods-in-comments
description: When referencing methods belonging to an outer, base, or external class in comments, qualify them with their class name like `ClassName::MethodName()`
rubric: readability
severity: nit
---

**Rule.** When referencing a method or function in comments that belongs to an
outer, base, or external class rather than the immediate class or interface
being documented, qualify the method with its class name (e.g.
`ClassName::MethodName()`). Do not leave external method references unqualified
when they could be mistaken for members of the current class.

**Why.** Unqualified method names in doc comments can mislead readers into
searching for the method on the immediate class or interface being documented.
Qualifying external, base, or enclosing class methods clarifies where the method
is defined and how components interact.

## Examples

Bad:

```cpp
// If `ClearSelection()` returns false, the value of `undo_remaining_` in
// `UndoReplaceSelection` needs to be set to 2.
```

Good:

```cpp
// If `CPWL_EditImpl::ClearSelection()` returns false, the value of
// `undo_remaining_` in `UndoReplaceSelection` needs to be set to 2.
```
