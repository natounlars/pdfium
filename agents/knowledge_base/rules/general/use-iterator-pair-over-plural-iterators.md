---
name: pdfium/use-iterator-pair-over-plural-iterators
description: When defining types or methods that bundle begin and end iterators, use suffixes like IteratorPair or Range rather than plural Iterators
rubric: readability
severity: nit
---

**Rule.** When declaring structs, type aliases, or functions that bundle or
return a pair of `begin` and `end` iterators, use explicit naming suffixes such
as `IteratorPair` (or `Range`) rather than plural `Iterators` (e.g.,
`WordRangeIteratorPair` instead of `WordRangeIterators`).

**Why.** Plural names like `Iterators` ambiguously imply a collection or
container of arbitrary iterators, whereas `IteratorPair` or `Range` clearly
signals a two-element begin/end boundary pair for iterating over a sequence.

## Examples

Bad:

```cpp
struct WordRangeIterators {
  WordIterator begin;
  WordIterator end;
};

WordRangeIterators GetWordRangeIterators(int32_t begin_index,
                                         int32_t end_index) const;
```

Good:

```cpp
struct WordRangeIteratorPair {
  WordIterator begin;
  WordIterator end;
};

WordRangeIteratorPair GetWordRangeIteratorPair(int32_t begin_index,
                                               int32_t end_index) const;
```
