---
name: pdfium/avoid-isolated-refactorings-of-sibling-idioms
description: When modifying idioms or structures mirrored across sibling functions, avoid isolated drive-by refactorings; keep implementations consistent or update all siblings in a dedicated change
rubric: change_scope
severity: should_fix
---

**Rule.** When modifying code that uses an idiom or implementation pattern
mirrored across sibling functions or overloads, avoid isolated, drive-by
refactorings or statement reorderings in only one instance. Either maintain
consistency with the existing sibling implementations, or systematically
refactor all related sibling functions together in a separate, dedicated
refactoring CL.

**Why.** Inconsistent idioms across sibling functions increase cognitive load
and make it ambiguous whether subtle structural differences are intentional or
accidental. Performing piecemeal refactorings alongside unrelated changes also
muddies review history and violates the practice of isolating refactorings into
dedicated changes.

## Examples

Bad:

```cpp
// Sibling functions in the file follow a shared setup idiom:
//   auto owned = std::make_unique<T>();
//   T& ref = *owned;
//   context->device = std::move(owned);
//   ref.AttachCanvas(canvas);

// In one function, a drive-by reordering diverges from the mirrored pattern:
auto device = std::make_unique<CFX_DefaultRenderDevice>();
device->AttachCanvas(reinterpret_cast<SkCanvas*>(canvas));
context->m_pDevice = std::move(device);
```

Good:

```cpp
// Maintain structural consistency across all sibling implementations:
auto owned_device = std::make_unique<CFX_DefaultRenderDevice>();
CFX_DefaultRenderDevice& device = *owned_device;
context->m_pDevice = std::move(owned_device);
device.AttachCanvas(reinterpret_cast<SkCanvas*>(canvas));

// Or refactor the idiom systematically across all sibling functions in a dedicated CL.
```
