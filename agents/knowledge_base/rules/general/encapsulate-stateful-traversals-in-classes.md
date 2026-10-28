---
name: pdfium/encapsulate-stateful-traversals-in-classes
description: When implementing stateful traversals or multi-step processing algorithms, encapsulate the execution loop inside the helper class instead of driving it from external free functions
rubric: design
severity: should_fix
---

**Rule.** When an algorithm maintains intermediate traversal state, queues, or
visited sets across steps, encapsulate the execution logic as member methods of
the traverser or context class. Avoid exposing step-by-step state manipulation
methods publicly to external free functions or caller loops; keep internal state
private and provide a high-level driver method or return computed results.

**Why.** Driving stateful algorithms from external free functions forces
internal state queues, stacks, and visited tracking to be exposed through public
helper methods. Encapsulating the traversal loop within the class keeps
intermediate state private, prevents caller misuse, and simplifies the caller
interface.

## Examples

Bad:

```cpp
class TraversalContext {
 public:
  const CPDF_Object* PopCurrentObject();
  void PushNewObject(const CPDF_Object* parent, const CPDF_Object* child);
  // ...
};

std::map<uint32_t, int> GetObjectsReferenceMap(const CPDF_Document* doc) {
  TraversalContext context(doc->GetRoot());
  while (const CPDF_Object* obj = context.PopCurrentObject()) {
    // Manually drive step-by-step queue manipulation from outside.
  }
  return context.TakeResults();
}
```

Good:

```cpp
class ObjectTreeTraverser {
 public:
  explicit ObjectTreeTraverser(const CPDF_Document* document);
  void Traverse();
  const std::map<uint32_t, int>& referenced_objects() const {
    return referenced_objects_;
  }

 private:
  void ProcessObject(const CPDF_Object* obj);

  std::queue<const CPDF_Object*> queue_;
  std::map<uint32_t, int> referenced_objects_;
};
```
