---
name: pdfium/prefer-get-ancestors-for-hierarchy-traversal
description: When declaring methods that return the chain of enclosing parent nodes in tree or hierarchy structures, name them GetAncestors rather than ambiguous names like GetParentPath
rubric: readability
severity: should_fix
---

**Rule.** In tree and hierarchy data structures (such as window, widget, or DOM
node hierarchies), name methods that traverse upwards to collect the sequence of
enclosing parent nodes using standard hierarchy terminology like GetAncestors()
rather than ambiguous names like GetParentPath(). Reserve 'path' terminology for
filesystem paths or graphics vector paths.

**Why.** In tree structures, the sequence of enclosing parent nodes up to the
root represents an ancestor chain. Using GetAncestors() communicates the
hierarchical relationship clearly and avoids confusion with filesystem file
paths or graphics drawing paths.

## Examples

Bad:

```cpp
class CPWL_Wnd {
 public:
  std::vector<UnownedPtr<CPWL_Wnd>> GetParentPath();
};
```

Good:

```cpp
class CPWL_Wnd {
 public:
  std::vector<UnownedPtr<CPWL_Wnd>> GetAncestors();
};
```
