---
name: pdfium/no-redundant-parentheses-in-initializations
description: Omit redundant parentheses in comparisons with logical operators, unary negations, ternary conditions, variable initializations, arithmetic expressions, and argument lists where operator precedence is unambiguous
rubric: readability
severity: nit
---

**Rule.** Do not wrap expressions in redundant enclosing parentheses when C++
operator precedence and expression boundaries are already unambiguous.

Specifically:
- **Comparisons & Logical Operators**: Do not put redundant parentheses around simple equality (`==`, `!=`) or relational (`<`, `>`, `<=`, `>=`) comparisons combined with logical operators (`&&`, `||`) in conditional statements or assertions (`CHECK`, `DCHECK`). Write `a == b && c != d` instead of `(a == b) && (c != d)`.
- **Unary Negations**: Write `!obj->method()`, `!ptr->Method()`, `!obj.IsValid()`, or `!func()` instead of `!(obj->method())`, `!(ptr->Method())`, or `!(func())`.
- **Ternary Conditions & Initializations**: Write `condition ? a : b` instead of `(condition) ? a : b`, and `type* p = base + offset;` instead of `type* p = (base + offset);`.
- **Arithmetic, Indexing & Bitwise Expressions**: Omit redundant parentheses around standalone variables, member accesses, or simple method calls (e.g., `var / 8` instead of `(var) / 8`, `y * source->GetPitch()` instead of `y * (source->GetPitch())`). Remove leftover parameter shielding when converting legacy C macros to C++ functions.
- **Function & Macro Arguments**: Write `Foo(a, b - 1)` or `CHECK(expr)` instead of `Foo(a, (b - 1))` or `CHECK((expr))`.

Reserve parentheses for complex binary expressions, compound conditions where grouping clarifies mixed logical operators (e.g., combining `&&` with `||`), or where required by language syntax.

**Why.** In C++, postfix expressions (member access `.`, `->`, function calls
`()`), unary operators (`!`), arithmetic/bitwise operators, and
relational/equality operators have higher precedence than logical operators
(`&&`, `||`), ternary operators, and assignment. Wrapping simple variables,
method calls, comparisons, pointer offsets, or macro arguments in redundant
parentheses introduces visual noise and clutter without altering evaluation
semantics or improving readability.

## Examples

Bad:

```cpp
// Redundant parentheses in comparisons, assertions, and negations:
if ((count > 0) && (total != 0)) {
  Process(count);
}
CHECK((status_ == FXCODEC_STATUS::kDecodeFinished) ||
      (status_ == FXCODEC_STATUS::kError));
if (!(object->IsString()) || !(reader.IsValid())) {
  return false;
}

// Redundant parentheses in variables, initializations, and ternaries:
dest_scan[(dest_idx) / 8] |= 1 << (7 - (dest_idx) % 8);
const uint8_t* row = static_cast<const uint8_t*>(buf) + y * (src->GetPitch());
const int* pEntry = (pList + i);
return (pattern_value) ? pattern_value->GetPattern() : nullptr;
```

Good:

```cpp
// Clean comparisons, assertions, and negations:
if (count > 0 && total != 0) {
  Process(count);
}
CHECK(status_ == FXCODEC_STATUS::kDecodeFinished ||
      status_ == FXCODEC_STATUS::kError);
if (!object->IsString() || !reader.IsValid()) {
  return false;
}

// Clean variables, initializations, and ternaries:
dest_scan[dest_idx / 8] |= 1 << (7 - dest_idx % 8);
const uint8_t* row = static_cast<const uint8_t*>(buf) + y * src->GetPitch();
const int* pEntry = pList + i;
return pattern_value ? pattern_value->GetPattern() : nullptr;
```
