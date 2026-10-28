---
name: pdfium/propagate-retainptr-instead-of-raw-pointers
description: Hold and propagate RetainPtr<T> in local variables, parameters, and traversal/visited containers instead of unwrapping return values to raw pointers
rubric: safety
severity: should_fix
---

**Rule.** When receiving or consuming APIs returning reference-counted objects
in RetainPtr<T>, store and propagate RetainPtr<T> (or RetainPtr<const T>) across
local variables, helper parameters, and traversal/work queues or visited
containers (std::queue, std::vector, std::set) rather than unwrapping with
.Get() or assigning to raw pointers (T* or const T*). Pass RetainPtr<T> by value
or with std::move() to downstream functions. Do not hold raw pointers for
objects whose lifetime depends on temporary RetainPtr return values (such as
child or indirect objects retrieved dynamically via GetDirect(), GetDict(), or
container accessors).

**Why.** Temporary RetainPtr<T> instances returned by value are destroyed at the
end of the full-expression. Extracting .Get() or assigning temporary return
values to raw pointers drops the reference count immediately, causing dangling
pointer and use-after-free crashes when dereferenced later or after being popped
from work queues. Holding and propagating RetainPtr<T> across call graphs and
containers preserves ownership safety and prevents lifetime bugs when underlying
objects or traversed graphs are modified.

## Examples

Bad:

```cpp
// Bad: Storing temporary RetainPtr return values or queue elements as raw pointers
const CPDF_Stream* pStream = spec.GetFileStream();  // Temporary destroyed immediately!

std::queue<const CPDF_Object*> object_queue;
void PushObject(RetainPtr<const CPDF_Object> obj) {
  object_queue.push(obj.Get());  // Raw pointer risks dangling reference in queue
}

const CPDF_Dictionary* pParam = nullptr;
if (pParams) {
  pParam = pParams->GetDictAt(0).Get();
}
dwStreamSize = DecodeInlineStream(src_span, width, height, decoder, pParam);
```

Good:

```cpp
// Good: Hold RetainPtr in local variables, queues, and downstream parameters
RetainPtr<const CPDF_Stream> pStream = spec.GetFileStream();

std::queue<RetainPtr<const CPDF_Object>> object_queue;
void PushObject(RetainPtr<const CPDF_Object> obj) {
  object_queue.push(std::move(obj));  // Keeps ref-counted object alive in queue
}

RetainPtr<const CPDF_Dictionary> pParam;
if (pParams) {
  pParam = pParams->GetDictAt(0);
}
dwStreamSize = DecodeInlineStream(src_span, width, height, decoder, std::move(pParam));
```
