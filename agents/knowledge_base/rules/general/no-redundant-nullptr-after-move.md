---
name: pdfium/no-redundant-nullptr-after-move
description: When transferring smart pointers via std::move(), do not redundantly assign to nullptr or call .reset() or .release(); pass or return std::move() directly
rubric: readability
severity: should_fix
---

**Rule.** Do not explicitly assign a smart pointer (such as RetainPtr<T>,
std::unique_ptr<T>, or scoped_refptr<T>) to nullptr, nor call .reset() or
.release(), after transferring its ownership via std::move(). Move constructors
and move assignment operators already leave the source smart pointer null. When
returning a moved smart pointer or member, return std::move(ptr) directly
instead of storing in a temporary variable, manually clearing the source, and
returning the temporary.

**Why.** Moving a smart pointer transfers resource ownership and automatically
nulls or empties the source pointer. Explicitly reassigning nullptr, calling
.reset(), or calling .release() on a moved-from pointer is redundant dead code
that adds unnecessary noise. Furthermore, calling .release() after a move is a
misleading no-op because ownership has already been relinquished to the callee.

## Examples

Bad:

```cpp
// Redundant .release() / .reset() / nullptr assignment after move:
cpage->InsertPageObjectAtIndex(index, std::move(page_obj_holder));
page_obj_holder.release();

CPDF_NonConstObjectWalker walker(std::move(object_to_decrypt));
object_to_decrypt = nullptr;

// Redundant temporary and manual nulling before return:
RetainPtr<const CPDF_Object> result = std::move(next_object_);
next_object_ = nullptr;
return result;
```

Good:

```cpp
// Pass directly via std::move() without redundant cleanup:
cpage->InsertPageObjectAtIndex(index, std::move(page_obj_holder));

CPDF_NonConstObjectWalker walker(std::move(object_to_decrypt));

// Return std::move() directly:
return std::move(next_object_);
```
