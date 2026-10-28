---
name: pdfium/clear-member-accumulator-state-on-entry
description: When a class method populates member containers or accumulator state during execution, clear that state on entry or pass it via local variables
rubric: correctness
severity: should_fix
---

**Rule.** When a class method populates and uses member containers, maps, or
accumulator fields during processing, explicitly clear or reset that member
state at the start of the method (or pass it on the stack as local parameters).
Do not allow stale member data to persist across repeated invocations of the
method on the same object instance.

**Why.** If an object instance is reused and a member container is not cleared
before populating it, previous execution state leaks into subsequent calls. This
causes duplicate entries, incorrect calculations, or state corruption across
repeated invocations.

## Examples

Bad:

```cpp
std::map<uint32_t, RetainPtr<const CPDF_Object>>
CPDF_FontSubsetter::GenerateObjectOverrides(
    pdfium::span<const uint32_t> new_obj_nums) {
  if (new_obj_nums.empty()) {
    return {};
  }
  // Stale entries from prior calls persist in member container.
  CollectSubsetCandidates(new_obj_nums);
  return BuildOverrides();
}
```

Good:

```cpp
std::map<uint32_t, RetainPtr<const CPDF_Object>>
CPDF_FontSubsetter::GenerateObjectOverrides(
    pdfium::span<const uint32_t> new_obj_nums) {
  if (new_obj_nums.empty()) {
    return {};
  }
  // Reset member accumulator on entry before repopulating.
  candidates_.clear();
  CollectSubsetCandidates(new_obj_nums);
  return BuildOverrides();
}
```
