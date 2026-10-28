---
name: pdfium/prefer-std-ranges-algorithms-over-manual-loops
description: When operating on whole containers or spans, prefer C++20 std::ranges algorithms over manual loops, .begin()/.end() iterator pairs, or std::transform with cast lambdas
rubric: readability
severity: should_fix
---

**Rule.** Prefer C++20 standard range algorithms (such as std::ranges::all_of,
std::ranges::any_of, std::ranges::none_of, std::ranges::find,
std::ranges::find_if, std::ranges::count, std::ranges::count_if,
std::ranges::binary_search, std::ranges::sort, std::ranges::reverse,
std::ranges::fill, std::ranges::equal, std::ranges::set_difference, or
std::ranges::copy) passing the container, span, or view directly, rather than
writing manual loops with accumulator variables/search flags or passing .begin()
and .end() (or std::begin()/std::end()) iterator pairs to legacy <algorithm>
overloads. Use concise lambdas or projections to express predicates directly.
Additionally, when copying between containers of implicitly convertible element
types, use std::ranges::copy directly instead of std::transform with a
static_cast lambda. Reserve iterator-pair overloads for partial subranges where
creating a subspan or subrange view is impractical.

**Why.** Range algorithms accept whole containers and views directly,
eliminating repetitive .begin()/.end() boilerplate, mutable accumulator state,
and potential off-by-one or mismatched iterator bugs while expressing
container-level intent declaratively. For convertible element types,
std::ranges::copy performs automatic conversions cleanly without redundant
std::transform boilerplate or cast lambdas.

## Examples

Bad:

```cpp
// Manual loop with accumulator
size_t count = 0;
for (const auto& [key, value] : reverse_map_) {
  if (value == charcode) {
    ++count;
  }
}

// Legacy iterator-pair algorithm overloads
std::reverse(order_.begin(), order_.end());
if (!std::binary_search(new_obj_nums.begin(), new_obj_nums.end(), root_obj)) {
  return;
}

// Redundant transform with cast lambda for convertible types
std::transform(paragraph_text.begin(), paragraph_text.end(),
               utf16_text_.begin(),
               [](wchar_t c) { return static_cast<char16_t>(c); });
```

Good:

```cpp
// Direct range algorithm with predicate lambda
size_t count = std::ranges::count_if(
    reverse_map_, [charcode](const auto& entry) {
      return entry.second == charcode;
    });

// Direct container passing via std::ranges algorithms
std::ranges::reverse(order_);
if (!std::ranges::binary_search(new_obj_nums, root_obj)) {
  return;
}

// Direct range copy without redundant transform lambda
std::ranges::copy(paragraph_text, utf16_text_.begin());
```
