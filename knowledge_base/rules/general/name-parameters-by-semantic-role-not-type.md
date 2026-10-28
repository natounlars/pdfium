---
name: pdfium/name-parameters-by-semantic-role-not-type
description: When naming function parameters and member variables, describe their specific semantic role rather than repeating their generic type or class name
rubric: readability
severity: nit
---

**Rule.** Name function parameters, local variables, and member variables after
their specific semantic role or purpose rather than repeating their generic type
or class name (such as naming a target node event_target or target rather than
node or pNode). Ensure parameter names remain consistent with associated class
members, accessors, and surrounding context.

**Why.** Generic type-based names obscure the functional role of the argument
and make call sites less self-documenting. Using role-based names clarifies
intent and prevents naming mismatches with associated member variables and
accessor methods.

## Examples

Bad:

```cpp
// Generic type name obscures the parameter's role
class EventParamScope {
 public:
  EventParamScope(CFXJSE_Engine* engine,
                  CXFA_Node* node,
                  CXFA_EventParam* event_param);
  CXFA_Node* GetEventTarget() const { return target_; }
 private:
  CXFA_Node* target_;
};
```

Good:

```cpp
// Semantic role name clarifies intent and matches accessors
class EventParamScope {
 public:
  EventParamScope(CFXJSE_Engine* engine,
                  CXFA_Node* event_target,
                  CXFA_EventParam* event_param);
  CXFA_Node* GetEventTarget() const { return event_target_; }
 private:
  CXFA_Node* event_target_;
};
```
