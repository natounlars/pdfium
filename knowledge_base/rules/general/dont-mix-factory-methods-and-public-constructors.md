---
name: pdfium/dont-mix-factory-methods-and-public-constructors
description: When designing class creation APIs with named static factory methods, make constructors private rather than mixing public constructors with factory methods
rubric: readability
severity: nit
---

**Rule.** Do not mix public constructors with named static factory methods (such
as `Create()`, `CreateFor...()`) in the same class. When introducing static
factory methods for specific creation modes, make the constructors private and
provide descriptive static factory methods for all modes.

**Why.** Mixing public constructors with named static factory methods creates an
asymmetric and confusing API where callers cannot easily determine the intended
use case of the public constructor. Making constructors private and naming all
instantiation entry points ensures consistent, self-documenting object creation.

## Examples

Bad:

```cpp
class CPDFSDK_AnnotIteration {
 public:
  static CPDFSDK_AnnotIteration CreateForDrawing(CPDFSDK_PageView* page_view);
  explicit CPDFSDK_AnnotIteration(CPDFSDK_PageView* page_view);
  ...
};
```

Good:

```cpp
class CPDFSDK_AnnotIteration {
 public:
  static CPDFSDK_AnnotIteration CreateForDrawing(CPDFSDK_PageView* page_view);
  static CPDFSDK_AnnotIteration CreateForHitTest(CPDFSDK_PageView* page_view);
  ...
 private:
  CPDFSDK_AnnotIteration(CPDFSDK_PageView* page_view, bool put_focused_annot_at_end);
};
```
