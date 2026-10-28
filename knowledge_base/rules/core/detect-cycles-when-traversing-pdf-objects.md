---
name: pdfium/core/detect-cycles-when-traversing-pdf-objects
description: When traversing PDF object hierarchies, detect cycles using a single visited set storing RetainPtr or object numbers and define VisitedSet type aliases
rubric: safety
severity: should_fix
---

**Rule.** When recursively or iteratively traversing hierarchical or linked PDF
object structures (such as form fields, widget hierarchies, page trees, actions,
bookmark nodes, functions, or parent dictionary chains), maintain a visited set
to detect circular references and prevent infinite recursion. Follow these
conventions for cycle-detection sets:
1. **Store smart pointers or object numbers**: Store RetainPtr<CPDF_Dictionary>, RetainPtr<const CPDF_Object>, or indirect object numbers (uint32_t), never raw pointers (const CPDF_Dictionary* or T*), to protect object lifetimes and prevent false-positive cycle matches or dangling pointer bugs caused by allocator address reuse during traversal or pruning passes.
2. **Use a single unified set**: When traversing structures that may contain both direct and indirect objects, track node pointers in a single std::set<RetainPtr<...>> rather than maintaining redundant dual tracking sets for indirect object numbers (GetObjNum()) versus direct object pointers.
3. **Define type aliases in base classes**: In class hierarchies with virtual loading or initialization methods (such as Load, Init, and v_Init), declare a using VisitedSet = std::set<RetainPtr<const CPDF_Object>>; alias in the base class and use it uniformly across all subclass signatures.

**Why.** PDF documents frequently contain malformed or circular references that
cause unbounded recursion, stack overflow, or infinite loops without cycle
detection. When objects are modified or destroyed during traversal (such as
during pruning passes) and subsequent operations trigger allocations, memory
allocators can reuse freed addresses. Storing raw pointers in visited sets
causes stale pointer collisions, use-after-free bugs, and false-positive cycle
matches on newly allocated objects, whereas RetainPtr guarantees object lifetime
safety. Additionally, in PDFium's in-memory model, pointer addresses uniquely
identify both direct and indirect objects, making separate object-number sets
redundant. Declaring a VisitedSet alias in base classes avoids verbose,
inconsistent method signatures across derived class hierarchies.

## Examples

Bad:

```cpp
// Variant 1: No cycle detection or storing raw pointers prone to address reuse
bool PruneField(RetainPtr<CPDF_Dictionary> field,
                std::set<const CPDF_Dictionary*>& visited) {
  RetainPtr<CPDF_Array> kids = field->GetMutableArrayFor("Kids");
  if (kids && visited.insert(field.Get()).second) {
    PruneField(kids.Get(), visited);
  }
  return false;
}

// Variant 2: Redundant dual tracking sets for obj numbers and direct pointers
std::set<uint32_t> visited_parent_obj_nums;
std::set<const CPDF_Dictionary*> visited_parent_dicts;
while (pp) {
  const uint32_t obj_num = pp->GetObjNum();
  if (obj_num) {
    if (!visited_parent_obj_nums.insert(obj_num).second)
      return nullptr;
  } else if (!visited_parent_dicts.insert(pp.Get()).second) {
    return nullptr;
  }
  pp = pp->GetDictFor("Parent");
}

// Variant 3: Raw pointer visited set across virtual hierarchy signatures
class CPDF_Function {
 public:
  bool Init(const CPDF_Object* pObj,
            std::set<const CPDF_Object*>* pVisited);
  virtual bool v_Init(const CPDF_Object* pObj,
                      std::set<const CPDF_Object*>* pVisited) = 0;
};
```

Good:

```cpp
// Variant 1: Visited set stores RetainPtr to prevent address reuse and cycles
bool PruneField(RetainPtr<CPDF_Dictionary> field,
                std::set<RetainPtr<CPDF_Dictionary>>& visited) {
  RetainPtr<CPDF_Array> kids = field->GetMutableArrayFor("Kids");
  if (kids && visited.insert(field).second) {
    PruneField(kids.Get(), visited);
  }
  return false;
}

// Variant 2: Single unified visited set tracking parent dictionaries
std::set<RetainPtr<const CPDF_Dictionary>> visited_parent_dicts;
while (pp) {
  if (!visited_parent_dicts.insert(pp).second)
    return nullptr;
  pp = pp->GetDictFor("Parent");
}

// Variant 3: VisitedSet alias with RetainPtr in base class virtual methods
class CPDF_Function {
 public:
  using VisitedSet = std::set<RetainPtr<const CPDF_Object>>;

  bool Init(const CPDF_Object* pObj, VisitedSet* pVisited);
  virtual bool v_Init(const CPDF_Object* pObj, VisitedSet* pVisited) = 0;
};
```
