---
name: pdfium/document-click-coordinates-in-embedder-tests
description: When simulating mouse clicks or spatial input events with coordinates in embedder tests, document the target UI control or user action
rubric: readability
severity: nit
---

**Rule.** In embedder and interactive form tests, precede hardcoded mouse click
coordinates and spatial input events with a comment explaining what target
widget, UI element, or user action the coordinates represent. Clarifying the
target element ensures test sequences remain maintainable when layout
coordinates change or tests fail.

**Why.** Raw (x, y) coordinates passed to form simulation APIs are opaque magic
numbers. If form rendering changes or a test regresses, comments identifying the
target UI component enable maintainers to quickly locate and update the expected
coordinates without reverse-engineering the PDF layout.

## Examples

Bad:

```cpp
FORM_OnLButtonDown(form_handle(), page(), 0, 446, 54);
FORM_OnLButtonUp(form_handle(), page(), 0, 446, 54);
```

Good:

```cpp
// Click down-arrow button, bringing up calendar widget.
FORM_OnLButtonDown(form_handle(), page(), 0, 446, 54);
FORM_OnLButtonUp(form_handle(), page(), 0, 446, 54);
```
