---
name: pdfium/prefer-explicit-container-range-constructor
description: When constructing or assigning a container from an iterator range, use explicit container constructor syntax with parentheses instead of braced initialization
rubric: readability
severity: nit
---

**Rule.** When initializing, constructing, or reassigning a container (such as
DataVector<T>, std::vector<T>, or std::deque<T>) from an iterator range, use
explicit constructor syntax with parentheses (e.g. Container<T>(first, last) or
.assign(first, last)) rather than braced initialization {first, last}. Avoid
{first, last} on containers because braced lists select initializer-list
constructors or assignments and obscure range construction.

**Why.** In C++, braced initialization {first, last} on a container with a
std::initializer_list constructor or assignment operator preferentially selects
the initializer list rather than the iterator range constructor, which either
fails to compile or unintentionally constructs a two-element container of
iterators. Using explicit constructor syntax Container<T>(first, last) clearly
indicates range construction and prevents semantic ambiguity.

## Examples

Bad:

```cpp
// Ambiguous braced assignment looks like a 2-element initializer list.
lookup_table_ = {str_span.begin(), str_span.end()};

// Braced construction prefers std::initializer_list over iterator range.
std::vector<uint8_t> buffer{span.begin(), span.end()};
```

Good:

```cpp
// Explicit constructor syntax clearly invokes the iterator range constructor.
lookup_table_ = DataVector<uint8_t>(str_span.begin(), str_span.end());

// Direct initialization with parentheses invokes range construction.
std::vector<uint8_t> buffer(span.begin(), span.end());
```
