---
name: pdfium/avoid-redundant-null-checks-on-guaranteed-non-null-pointers
description: Enforce non-null invariants at container insertion and omit redundant or speculative defensive null and type checks across downstream consumers and accessors
rubric: change_scope
severity: should_fix
---

**Rule.** Maintain non-null invariants by filtering out null or invalid pointers
at insertion points (such as before push_back() or insert()) rather than
allowing nulls to propagate. Downstream consumers, iteration loops, and object
accessors should omit redundant or speculative runtime null and type checks
(such as if (item) or chained dynamic casting checks) on objects and collections
guaranteed to hold valid pointers, using assertions (DCHECK or CHECK) if
verifying an invariant contract is needed. When fixing bugs or crashes, scope
changes to resolving the reproducible failure without adding unmotivated
defensive branches across surrounding methods.

**Why.** Filtering at insertion and upholding object invariants establishes
clear interface contracts, preventing latent null-dereference crashes and
eliminating dead, untested defensive branches across downstream consumers,
getters, and iteration sites.

## Examples

Bad:

```cpp
// Inserting unchecked pointers into a container:
array_keep_items_.push_back(child_item);

// Scattering defensive null checks across downstream consumer loops:
for (CXFA_ContentLayoutItem* item : array_keep_items_) {
  if (item) {
    layout_item_->RemoveChild(item);
  }
}

// Speculative defensive type/null check on accessor:
CXFA_TextLayout* CXFA_Node::GetTextLayout() {
  return layout_data_ && layout_data_->AsTextLayoutData()
             ? layout_data_->AsTextLayoutData()->GetTextLayout()
             : nullptr;
}
```

Good:

```cpp
// Enforce non-null invariant at insertion:
if (child_item) {
  array_keep_items_.push_back(child_item);
}

// Downstream consumers iterate directly without redundant null checks:
for (CXFA_ContentLayoutItem* item : array_keep_items_) {
  layout_item_->RemoveChild(item);
}

// Accessor relies on established object invariants:
CXFA_TextLayout* CXFA_Node::GetTextLayout() {
  return layout_data_ ? layout_data_->AsTextLayoutData()->GetTextLayout()
                      : nullptr;
}
```
