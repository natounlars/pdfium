---
name: pdfium/eliminate-unused-or-invariant-parameters
description: When designing or refactoring function, helper, or lambda signatures, eliminate unused, invariant, presence-only, or redundant parameters derivable from other passed objects
rubric: design
severity: should_fix
---

**Rule.** Do not declare or retain unnecessary parameters in function, member,
getter, non-virtual method, helper, or lambda signatures unconstrained by
external interfaces or virtual overrides. Specifically:
1. **Unused or obsolete parameters**: Remove dead arguments that are not utilized in the function body.
2. **Invariant or constant arguments**: Eliminate parameters where all current call sites pass the exact same constant value (such as a boolean flag, initial recursion depth/level, offset 0, or sentinel mask); handle the invariant value internally and simplify the function body directly.
3. **Redundant derivable parameters**: Omit parameters whose values can be directly queried or retrieved from another parameter already being passed (e.g., passing both an object and its sub-field or getter result); inspect the primary object directly inside the callee unless caching or an explicit override value is required.
4. **Emptiness or presence checks**: Do not pass unused objects or containers solely for presence or emptiness checks; pass conditionally needed data directly as a nullable pointer (`const T*`) or `std::optional`.

When removing unused or redundant parameters, update the method name if its original name reflected omitted caller context.

**Why.** Retaining dead, invariant, presence-only, or redundant parameters
clutters function signatures and call sites with boilerplate arguments, obscures
actual data dependencies, and misleads readers about which inputs actually vary
or influence behavior. Redundant arguments also increase the risk of passing
mismatched values and couple signatures to internal callee implementation
details. Keeping signatures minimal and handling constant invariants or
sub-object retrieval internally clarifies intent, avoids premature
generalization, and reduces maintenance overhead.

## Examples

Bad:

```cpp
// 1. Invariant parameter where all callers pass the same constant:
int CFX_SubstFont::GetEmboldenLevel(bool font_style) const {
  return font_style ? (weight_ / 24) : (weight_ / 16);
}
int level = subst_font->GetEmboldenLevel(/*font_style=*/false);

// 2. Redundant parameter derivable from primary object (text->GetFont()):
void AddUsedText(const CPDF_TextObject* text,
                 CPDF_Font* font,
                 SubsetCandidate& candidate);
AddUsedText(text, text->GetFont().Get(), candidate);

// 3. Unused container passed solely to check emptiness for optional data:
void DrawGouraud(const RetainPtr<CFX_DIBitmap>& bitmap,
                 const std::vector<std::unique_ptr<CPDF_Function>>& funcs,
                 const std::array<FX_ARGB, kShadingSteps>& shading_steps) {
  if (funcs.empty()) { ... } else { ... shading_steps[i] ... }
}

// 4. Dead sentinel parameter and unused caller context in helper name:
void CFX_CSSRuleCollection::AddRulesFromSheet(
    const CFX_CSSStyleSheet* sheet,
    CFX_CSSStyleRule* rule,
    Mask<WidgetStyle> styles_removed) {
  properties_.styles_ &= ~styles_removed;  // All callers pass ~Mask<WidgetStyle>{}
}
```

Good:

```cpp
// 1. Invariant constant handled internally; signature simplified:
int CFX_SubstFont::GetEmboldenLevel() const {
  return weight_ / 16;
}
int level = subst_font->GetEmboldenLevel();

// 2. Callee queries font directly from the primary object:
void AddUsedText(const CPDF_TextObject* text, SubsetCandidate& candidate) {
  CPDF_Font* font = text->GetFont();
  ...
}
AddUsedText(text, candidate);

// 3. Unused container removed; optional data passed as nullable pointer:
void DrawGouraud(const RetainPtr<CFX_DIBitmap>& bitmap,
                 const std::array<FX_ARGB, kShadingSteps>* shading_steps) {
  if (shading_steps) { ... (*shading_steps)[i] ... } else { ... }
}

// 4. Removed unused parameter/sentinel and updated method name:
void CFX_CSSRuleCollection::AddRule(CFX_CSSStyleRule* rule) {
  properties_.styles_ = Mask<WidgetStyle>{};
}
```
