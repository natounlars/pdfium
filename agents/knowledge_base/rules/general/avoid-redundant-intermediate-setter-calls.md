---
name: pdfium/avoid-redundant-intermediate-setter-calls
description: When computing derived object properties, pass intermediate calculation results directly into transformation helpers instead of writing and immediately overwriting state with redundant setter calls
rubric: readability
severity: nit
---

**Rule.** Do not assign intermediate values to object members or setter methods
only to immediately read them back as inputs for transformation calculations and
overwrite object state. Pass intermediate values directly into the calculation
helper or transformation method.

**Why.** Writing intermediate values to object state and immediately overwriting
them performs redundant object mutations, obscures data flow, and impairs code
readability.

## Examples

Bad:

```cpp
m_pLayoutData->SetWidgetHeight(pTextLayout->GetLayoutHeight());
m_pLayoutData->SetWidgetHeight(
    CalculateWidgetAutoHeight(m_pLayoutData->GetWidgetHeight()));
```

Good:

```cpp
m_pLayoutData->SetWidgetHeight(
    CalculateWidgetAutoHeight(pTextLayout->GetLayoutHeight()));
```
