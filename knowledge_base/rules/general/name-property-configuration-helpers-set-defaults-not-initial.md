---
name: pdfium/name-property-configuration-helpers-set-defaults-not-initial
description: When defining helper functions that configure default properties on an object without performing its lifecycle initialization, name them Set...Defaults rather than Initialize...
rubric: readability
severity: nit
---

**Rule.** Do not name helper functions Initialize... if they only configure
default properties or initial settings on an object without executing its
initialization lifecycle. Name them Set...Defaults or use descriptive
setter/configuration names instead, reserving Initialize... for functions that
perform actual object initialization.

**Why.** Naming a property configuration helper Initialize... creates confusion
about object state and lifecycle, especially when callers must subsequently
invoke the object's own Initialize() method to complete setup.

## Examples

Bad:

```cpp
void InitializeVariableTextWithDefaults(CPVT_VariableText& vt) {
  vt.SetFontSize(10.0f);
  vt.SetPlateRect(CFX_FloatRect(0, 0, 1000, 1000));
}

InitializeVariableTextWithDefaults(vt);
vt.SetTextDirection(direction);
vt.Initialize();
```

Good:

```cpp
void SetVariableTextDefaults(CPVT_VariableText& vt) {
  vt.SetFontSize(10.0f);
  vt.SetPlateRect(CFX_FloatRect(0, 0, 1000, 1000));
}

SetVariableTextDefaults(vt);
vt.SetTextDirection(direction);
vt.Initialize();
```
