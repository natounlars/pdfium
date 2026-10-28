---
name: pdfium/declare-one-variable-per-line
description: When declaring local, member, or constant variables in C++, declare each variable in its own statement on a dedicated line rather than combining multiple declarations with commas
rubric: readability
severity: should_fix
---

**Rule.** Declare each variable, member, or constant in its own separate
declaration statement on a dedicated line. Do not combine multiple variable
declarations into a single comma-separated statement (such as `Type a, b;` or
`int x = 0, y = 0;`), and initialize variables at declaration where possible.

**Why.** Declaring one variable per line complies with Chromium and Google C++
style conventions, improves readability, simplifies git diffs and blame history,
avoids confusion regarding pointer/reference modifiers or type qualifiers, and
allows each variable to have individual initializers or comments.

## Examples

Bad:

```cpp
// Multiple variables declared in a single comma-separated statement.
unsigned int red, green, blue;
double char_left, char_right, char_bottom, char_top;
int start_offset = 0, end_offset = 0;
CubicBezierPatch top, bottom;
```

Good:

```cpp
// Each variable declared in its own separate statement on a dedicated line.
unsigned int red;
unsigned int green;
unsigned int blue;
double char_left;
double char_right;
double char_bottom;
double char_top;
int start_offset = 0;
int end_offset = 0;
CubicBezierPatch top;
CubicBezierPatch bottom;
```
