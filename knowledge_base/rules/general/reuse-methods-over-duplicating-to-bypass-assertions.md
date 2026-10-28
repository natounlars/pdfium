---
name: pdfium/reuse-methods-over-duplicating-to-bypass-assertions
description: When extending functionality or supporting new callers, reuse existing methods and relax overly restrictive assertions rather than duplicating identical method logic
rubric: design
severity: should_fix
---

**Rule.** Reuse existing methods rather than duplicating their logic under a new
name. If an existing method contains an overly restrictive assertion (such as a
DCHECK restricting caller types or object kinds) that prevents broader reuse,
relax or remove the assertion instead of copying the implementation into a
sibling function.

**Why.** Duplicating method bodies to bypass restrictive assertions creates
redundant maintenance overhead and causes duplicated logic to drift out of sync.
Removing or relaxing obsolete preconditions allows code to remain unified and
generic across all valid callers.

## Examples

Bad:

```cpp
void CPDF_PageContentGenerator::GenerateContent() {
  DCHECK(obj_holder_->IsPage());
  std::map<int32_t, fxcrt::ostringstream> new_stream_data =
      GenerateModifiedStreams();
  if (new_stream_data.empty()) {
    return;
  }
  UpdateContentStreams(std::move(new_stream_data));
  UpdateResourcesDict();
}

void CPDF_PageContentGenerator::GenerateHolderStreamContent() {
  std::map<int32_t, fxcrt::ostringstream> new_stream_data =
      GenerateModifiedStreams();
  if (new_stream_data.empty()) {
    return;
  }
  UpdateContentStreams(std::move(new_stream_data));
  UpdateResourcesDict();
}
```

Good:

```cpp
void CPDF_PageContentGenerator::GenerateContent() {
  std::map<int32_t, fxcrt::ostringstream> new_stream_data =
      GenerateModifiedStreams();
  if (new_stream_data.empty()) {
    return;
  }
  UpdateContentStreams(std::move(new_stream_data));
  UpdateResourcesDict();
}
```
