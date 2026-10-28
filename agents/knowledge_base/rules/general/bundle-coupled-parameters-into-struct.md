---
name: pdfium/bundle-coupled-parameters-into-struct
description: When multiple nullable function parameters or out-parameters are interdependent and must be provided together, bundle them into a struct instead of asserting matching nullity at runtime
rubric: readability
severity: should_fix
---

**Rule.** Combine tightly coupled function parameters or out-parameters that
must be provided or omitted together into a dedicated struct. Avoid passing
separate nullable pointers that require runtime assertions or conditional checks
to verify matching presence or nullity.

**Why.** Bundling interdependent parameters into a struct makes invalid argument
combinations unrepresentable at compile time, simplifies function signatures,
and removes the need for defensive runtime nullity checks or assertions across
multiple pointer arguments.

## Examples

Bad:

```cpp
RetainPtr<const CPDF_Object> SearchNameNodeByNameInternal(
    const RetainPtr<CPDF_Dictionary>& pNode,
    const WideString& csName,
    int nLevel,
    size_t* nIndex,
    RetainPtr<CPDF_Array>* ppFind,
    int* pFindIndex,
    std::set<uint32_t>* seen_obj_nums) {
  CHECK_EQ(ppFind == nullptr, pFindIndex == nullptr);
  // ...
}
```

Good:

```cpp
struct NodeToInsert {
  RetainPtr<CPDF_Array> names;
  int index = -1;
};

RetainPtr<const CPDF_Object> SearchNameNodeByNameInternal(
    const RetainPtr<CPDF_Dictionary>& pNode,
    const WideString& csName,
    int nLevel,
    size_t* nIndex,
    NodeToInsert* node_to_insert,
    std::set<uint32_t>* seen_obj_nums) {
  // ...
}
```
