---
name: pdfium/prefer-struct-forward-declaration-over-typedef-struct
description: When forward-declaring C struct types in C++ code, use direct struct forward declarations rather than C-style typedef struct declarations
rubric: readability
severity: should_fix
---

**Rule.** In C++ headers and source files, forward-declare external C struct
types directly with `struct StructName;` (or refer to `struct StructName*`)
rather than introducing C-style `typedef struct StructName AliasName;`
declarations or redundant `typedef struct Foo Foo;` aliases.

**Why.** In C++, struct tags are first-class type names in the ordinary type
namespace. Direct `struct StructName;` forward declarations are standard in C++
and avoid creating unnecessary C-style typedef aliases in internal C++ headers
and translation units.

## Examples

Bad:

```cpp
typedef struct BrotliDecoderStateStruct BrotliDecoderState;

struct BrotliDeleter {
  void operator()(BrotliDecoderState* ptr) const;
};
```

Good:

```cpp
struct BrotliDecoderStateStruct;

struct BrotliDecoderStateDeleter {
  void operator()(struct BrotliDecoderStateStruct* ptr) const;
};
```
