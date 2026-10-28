---
name: pdfium/use-insert-into-for-container-helpers
description: When naming helper methods that insert elements into an internal container, use InsertInto<Container> rather than Insert<Container> to clarify destination semantics
rubric: readability
severity: nit
---

**Rule.** Name container insertion helper methods InsertInto<Container>() (such
as InsertIntoMap() or InsertIntoList()) rather than Insert<Container>() when
inserting elements into a member container. Using InsertInto clarifies that
entries are being added into the destination container rather than inserting a
container object itself.

**Why.** A method named Insert<Container>() (such as InsertMultimap) is
ambiguous and can be misread as inserting a container object into another
structure rather than adding an entry into that member container. Prepending
Into clarifies the destination container.

## Examples

Bad:

```cpp
// Inserts a new entry into `multimap_`.
void InsertMultimap(uint32_t code, uint32_t destcode);
```

Good:

```cpp
// Inserts a new entry into `multimap_`.
void InsertIntoMultimap(uint32_t code, uint32_t destcode);
```
