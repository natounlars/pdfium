---
name: pdfium/separate-traversal-collection-from-analysis
description: When implementing complex tree or graph algorithms, separate the traversal and collection pass from subsequent stateful analysis, validation, or aggregation passes
rubric: design
severity: should_fix
---

**Rule.** When implementing complex tree or graph operations (such as reference
tracking, cycle detection, or object resolution), separate the traversal and
collection pass from subsequent stateful analysis or aggregation passes. Have
the initial traversal crawl the tree and collect elements into an intermediate
flat container (such as std::vector), and process that container in dedicated
analysis functions rather than interleaving stateful updates inside the
traversal loop.

**Why.** Interleaving tree crawling with complex state tracking, cycle checks,
and multi-step aggregations leads to tangled control flow and tightly coupled
logic. Separating collection from analysis makes each pass modular, readable,
and independently testable.

## Examples

Bad:

```cpp
std::map<uint32_t, int> GetObjectsReferenceMap(CPDF_ObjectContext& context) {
  std::map<uint32_t, int> referenced_objects;
  std::set<uint32_t> seen_ref_objects;
  while (const CPDF_Object* current = context.PopCurrentObject()) {
    // Interleaved tree crawling, indirect resolution, cycle checks, and counts.
    uint32_t ref_num = current->GetRefNumber();
    if (ref_num != 0 && !seen_ref_objects.contains(ref_num)) {
      ++referenced_objects[ref_num];
      seen_ref_objects.insert(ref_num);
    }
  }
  return referenced_objects;
}
```

Good:

```cpp
void Traverse() {
  CalculateReferenceCounts(GetReferenceEntries());
}

std::vector<ReferenceEntry> GetReferenceEntries() {
  // Pass 1: Crawl the object tree and collect raw reference entries.
  std::vector<ReferenceEntry> entries;
  while (const CPDF_Object* current = context_.PopCurrentObject()) {
    entries.push_back({current->GetRefNumber(), current->GetDirect()});
  }
  return entries;
}

void CalculateReferenceCounts(const std::vector<ReferenceEntry>& entries) {
  // Pass 2: Aggregate reference counts and check for cycles or self-references.
  for (const auto& entry : entries) {
    if (entry.ref_num != 0 && !seen_objects_.contains(entry.ref_num)) {
      ++referenced_objects_[entry.ref_num];
      seen_objects_.insert(entry.ref_num);
    }
  }
}
```
