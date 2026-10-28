---
name: pdfium/document-non-obvious-collision-checks
description: When generating unique names or identifiers by checking candidates against secondary or removed collections, add explanatory comments detailing why secondary maps are checked for collisions
rubric: readability
severity: nit
---

**Rule.** When generating unique names, keys, or identifiers by probing
candidate values against multiple collections or secondary/shadow maps (such as
cached, inactive, detached, or removed item tables), add explanatory comments
clarifying why secondary collections must be checked. Document that removed or
inactive entries may be restored or reused to prevent maintainers from
misunderstanding or mistakenly deleting the collision check.

**Why.** Checking secondary or removed item collections during unique identifier
generation is non-obvious to readers because detached or inactive items appear
irrelevant at first glance. Explaining the lifecycle (e.g., that removed items
can be restored back into the primary collection) prevents maintainers from
erroneously removing or refactoring away necessary collision checks.

## Examples

Bad:

```cpp
    name = ByteString::Format("FX%c%d", type[0], idnum);
    if (resource_dict->KeyExist(name)) {
      idnum++;
      continue;
    }

    if (removed_resource_map && pdfium::Contains(*removed_resource_map, name)) {
      idnum++;
      continue;
    }
```

Good:

```cpp
    name = ByteString::Format("FX%c%d", type[0], idnum);
    // Avoid name collisions with existing `resource_dict` entries.
    if (resource_dict->KeyExist(name)) {
      idnum++;
      continue;
    }

    // Also avoid collisions with entries in `removed_resource_map`, since those
    // entries may move back into `resource_dict`.
    if (removed_resource_map && pdfium::Contains(*removed_resource_map, name)) {
      idnum++;
      continue;
    }
```
