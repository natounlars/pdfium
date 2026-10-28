---
name: pdfium/rely-on-cfx-matrix-default-identity-initialization
description: When constructing or assigning a CFX_Matrix, rely on its default constructor initializing to the identity matrix instead of explicitly passing (1, 0, 0, 1, 0, 0)
rubric: readability
severity: nit
---

**Rule.** Do not explicitly construct, reset, or assign an identity matrix using
six-parameter element values (such as CFX_Matrix(1, 0, 0, 1, 0, 0)) when a
CFX_Matrix is already default-constructed or can be default-initialized. Rely on
CFX_Matrix's default constructor, which initializes elements to the standard
identity matrix (a=1, b=0, c=0, d=1, e=0, f=0), or use empty constructor syntax
CFX_Matrix() / {} where an explicit value is required.

**Why.** CFX_Matrix defines in-class member initializers for the identity
transformation (a=1, d=1, and zero off-diagonals/translations). Explicitly
writing out all six identity components adds redundant visual noise and obscures
conditional assignments where default initialization already handles the
identity or unrotated case.

## Examples

Bad:

```cpp
CFX_Matrix matrix;
switch (page_rotation % 4) {
  case 1:
    matrix = CFX_Matrix(0, -1, 1, 0, 0, height);
    break;
  case 2:
    matrix = CFX_Matrix(-1, 0, 0, -1, width, height);
    break;
  default:
    matrix = CFX_Matrix(1, 0, 0, 1, 0, 0);
    break;
}
```

Good:

```cpp
CFX_Matrix matrix;
switch (page_rotation % 4) {
  case 1:
    matrix = CFX_Matrix(0, -1, 1, 0, 0, height);
    break;
  case 2:
    matrix = CFX_Matrix(-1, 0, 0, -1, width, height);
    break;
  default:
    break;
}
```
