---
name: pdfium/prefer-compound-container-over-parallel-containers
description: When managing one-to-many unique associations, use a single compound container like std::map<Key, std::set<Value>> instead of maintaining parallel containers in sync
rubric: design
severity: should_fix
---

**Rule.** When storing one-to-many unique mappings or associations, prefer a
single compound container (such as `std::map<Key, std::set<Value>>` or
`std::unordered_map<Key, std::set<Value>>`) over maintaining multiple parallel
containers in sync (such as a `std::multimap` alongside a
`std::set<std::pair<Key, Value>>` for deduplication). Avoid duplicating state
across separate data structures that must be manually synchronized on every
insertion or update.

**Why.** Maintaining parallel data structures to track identical state increases
memory overhead, requires error-prone manual synchronization on updates, and
complicates data lookups compared to querying a single unified container.

## Examples

Bad:

```cpp
// Bad: Two parallel containers require synchronized insertions to prevent duplicates.
std::set<std::pair<uint32_t, uint32_t>> seen_mappings;
std::multimap<uint32_t, uint32_t> mappings;

void AddMapping(uint32_t src, uint32_t dest) {
  if (seen_mappings.insert({src, dest}).second) {
    mappings.emplace(src, dest);
  }
}
```

Good:

```cpp
// Good: A single compound container guarantees uniqueness and avoids synchronization.
std::map<uint32_t, std::set<uint32_t>> mappings;

void AddMapping(uint32_t src, uint32_t dest) {
  mappings[src].insert(dest);
}
```
