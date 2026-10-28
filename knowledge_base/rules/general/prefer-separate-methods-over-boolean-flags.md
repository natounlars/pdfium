---
name: pdfium/prefer-separate-methods-over-boolean-flags
description: When designing functions with alternative behavior or side effects, prefer separate dedicated methods over adding boolean flag parameters
rubric: design
severity: should_fix
---

**Rule.** Avoid adding boolean flag parameters to functions or methods to toggle
optional behavior, alternate branching paths, or side effects. Prefer splitting
the behavior into distinct, dedicated functions or composing single-purpose
operations at the call site.

**Why.** Boolean flag parameters obscure call-site intent, conflate multiple
responsibilities within a single function, and frequently necessitate inline
argument comments like /*param=*/true. Providing separate, single-purpose
methods produces a cleaner and more maintainable API.

## Examples

Bad:

```cpp
// In header:
virtual void DeletePage(int page_index, bool set_to_null) = 0;

// At call sites:
extension->DeletePage(page_index, /*set_to_null=*/false);
pDoc->DeletePage(page_index, /*set_to_null=*/true);
```

Good:

```cpp
// In header:
virtual uint32_t DeletePage(int page_index) = 0;
void SetPageToNullObject(uint32_t page_obj_num);

// At call sites:
const uint32_t page_obj_num = pExtension ? pExtension->DeletePage(page_index)
                                         : pDoc->DeletePage(page_index);
pDoc->SetPageToNullObject(page_obj_num);
```
