---
name: pdfium/avoid-use-after-move
description: When transferring objects or smart pointers with std::move(), do not access the variable in subsequent operations or sibling call arguments; move only on final use.
rubric: correctness
severity: blocking
---

**Rule.** Do not access, dereference, or pass an object or smart pointer (such
as RetainPtr<T> or std::unique_ptr<T>) after or concurrently with transferring
it via std::move(). When a variable is needed across multiple operations, pass
it directly or by reference to retain ownership and only apply std::move() on
its final use. Additionally, do not access members, methods, or properties of an
object within the same function call argument list where that object is passed
via std::move(); extract any required properties into local variables before
making the function call.

**Why.** Transferring ownership via std::move() leaves the original variable in
a moved-from state (such as null for smart pointers like RetainPtr and
std::unique_ptr). Subsequent reads or method calls using the moved-from variable
lead to use-after-move logic bugs and null dereferences. Furthermore, C++
function argument evaluation order is indeterminately sequenced; if
std::move(ptr) evaluates before a sibling argument accessing ptr->foo(), the
sibling argument operates on a moved-from or null pointer, resulting in
undefined behavior or crashes.

## Examples

Bad:

```cpp
// Bad: Use-after-move across subsequent operations
auto new_form = std::make_unique<CPDF_Form>(
    document.Get(), page->GetMutableResources(), std::move(stream));
new_form->ParseContent();

CPDF_Form* result = new_form.get();
ap_map_[stream] = std::move(new_form);

// Bad: Accessing moved object in sibling argument of the same function call
return StartDIBitsSkia(
    std::move(pSource),
    FX_RECT(0, 0, pSource->GetWidth(), pSource->GetHeight()),
    /*alpha=*/1.0f, color, matrix, sampling_options, blend_type);
```

Good:

```cpp
// Good: Pass directly or retain reference across operations, moving only on final use
auto new_form = std::make_unique<CPDF_Form>(
    document.Get(), page->GetMutableResources(), stream);
new_form->ParseContent();

CPDF_Form* result = new_form.get();
ap_map_[stream] = std::move(new_form);

// Good: Extract properties to local variables before moving in the argument list
FX_RECT rect(0, 0, pSource->GetWidth(), pSource->GetHeight());
return StartDIBitsSkia(std::move(pSource), rect, /*alpha=*/1.0f, color,
                       matrix, sampling_options, blend_type);
```
