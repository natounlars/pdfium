---
name: pdfium/avoid-redundant-associative-lookup
description: When querying, inserting, updating, or extracting elements in associative containers, use insert(), try_emplace(), extract(key), or reuse find() iterators instead of redundant lookups
rubric: safety
severity: should_fix
---

**Rule.** Avoid redundant lookups in associative containers (such as std::map,
std::set, std::unordered_map, std::unordered_set, or base::flat_map). When
conditionally inserting or updating entries, call insert() or try_emplace()
directly and inspect the returned insertion boolean or iterator pair (e.g.,
.second or [it, inserted]) rather than performing a separate contains(),
count(), or find() check beforehand or calling find() followed by operator[] on
a miss. When querying before accessing existing entries, reuse the iterator
returned by find() rather than calling pdfium::Contains(), contains(), or
count() followed by operator[]. When extracting elements or node handles by key,
call container.extract(key) directly and inspect !node.empty() rather than
calling find(key) followed by extract(it).

**Why.** Performing separate containment checks (such as contains(), count(),
pdfium::Contains(), or find()) prior to inserting, accessing via operator[], or
extracting elements executes multiple key lookups, hash computations, or tree
traversals for the same key. Using insert() or try_emplace() directly, reusing
find() iterators, or calling extract(key) directly guarantees a single lookup
for existence checking, insertion, update, or node extraction.

## Examples

Bad:

```cpp
// Redundant containment check before insertion
if (visited.contains(obj_num)) {
  return false;
}
visited.insert(obj_num);

// Redundant find followed by operator[] on insertion
auto it = map.find(code);
if (it != map.end()) {
  it->second = std::min(it->second, destcode);
} else {
  map[code] = destcode;
}

// Redundant find followed by extract(it)
auto it = saved_resources.find(key);
if (it != saved_resources.end()) {
  auto node = saved_resources.extract(it);
  dict->SetFor(node.key(), std::move(node.mapped()));
}
```

Good:

```cpp
// Single lookup via insert() checking returned boolean
if (!visited.insert(obj_num).second) {
  return false;
}

// Single lookup via insert() returning [iterator, inserted]
auto [it, inserted] = map.insert({code, destcode});
if (!inserted) {
  it->second = std::min(it->second, destcode);
}

// Single lookup via extract(key) checking node handle
auto node = saved_resources.extract(key);
if (!node.empty()) {
  dict->SetFor(node.key(), std::move(node.mapped()));
}
```
