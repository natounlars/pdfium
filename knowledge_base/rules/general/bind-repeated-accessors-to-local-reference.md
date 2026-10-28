---
name: pdfium/bind-repeated-accessors-to-local-reference
description: When querying, checking, or mutating an object or container element across multiple expressions, bind the accessor or element lookup to a local variable or reference.
rubric: readability
severity: should_fix
---

**Rule.** When checking, asserting on, querying, or mutating an object,
sub-state, or container/span element across multiple expressions in a function
or test (including across `if`-conditions, assertions like `ASSERT_TRUE`, or
member assignments), bind the accessor result or element lookup to a local
pointer or reference (such as `const Type* local = GetFoo();`, `Type& local =
mutable_foo();`, `Type& item = container.front();`, or an `if`-init binding like
`if (auto* item = GetItem(); item)`). Avoid repeatedly invoking accessors (e.g.,
`front()`, `back()`, `operator[]`, `GetFoo()`, `mutable_foo()`), re-fetching
pointers across assertions, or mixing const and mutable getters for the same
object within scope. Additionally, if an accessed item is already guaranteed
non-null by preceding logic (such as an element unconditionally inserted
immediately beforehand), omit redundant null checks.

**Why.** Binding repeated accessor lookups or container element accesses to a
local variable or reference eliminates redundant function calls and indexing
expressions, reduces line clutter, prevents mixing const and mutable getters for
the same object, and clarifies intent across assertions, conditional checks, and
mutations.

## Examples

Bad:

```cpp
// Bad: Repeatedly calling container element accessors on front()/back()/indexing.
pCharPos.front().m_GlyphIndex = pFont->GetGlyphIndex(wForm);
#if BUILDFLAG(IS_APPLE)
pCharPos.front().m_ExtGID = pCharPos.front().m_GlyphIndex;
#endif
pCharPos.front().m_FontCharWidth = iCharWidth;

// Bad: Redundantly calling accessors across checks and mutations, or across assertions.
void CPDF_PageObject::TransformGeneralState(const CFX_Matrix& matrix) {
  if (!general_state().HasRef()) {
    return;
  }
  mutable_general_state().GetMutableMatrix()->Concat(matrix);
}

ASSERT_TRUE(parser().GetCrossRefTableForTesting());
const auto& objects_info =
    parser().GetCrossRefTableForTesting()->objects_info();

// Bad: Repeated getter across if-condition and body, or redundant null check on guaranteed item.
undo_stack_.AddItem(std::make_unique<UndoClear>());
if (!is_undo_cleared && undo_stack_.GetLastAddItem()) {
  undo_stack_.GetLastAddItem()->SetUndoRemain(2);
}
```

Good:

```cpp
// Good: Bind container element to a local reference.
TextCharPos& front_ref = pCharPos.front();
front_ref.m_GlyphIndex = pFont->GetGlyphIndex(wForm);
#if BUILDFLAG(IS_APPLE)
front_ref.m_ExtGID = front_ref.m_GlyphIndex;
#endif
front_ref.m_FontCharWidth = iCharWidth;

// Good: Bind accessor result to a local reference or pointer before checking/asserting.
void CPDF_PageObject::TransformGeneralState(const CFX_Matrix& matrix) {
  CPDF_GeneralState& general_state = mutable_general_state();
  if (!general_state.HasRef()) {
    return;
  }
  general_state.GetMutableMatrix()->Concat(matrix);
}

const CPDF_CrossRefTable* cross_ref_table =
    parser().GetCrossRefTableForTesting();
ASSERT_TRUE(cross_ref_table);
const auto& objects_info = cross_ref_table->objects_info();

// Good: Omit redundant null check for guaranteed item, or bind in if-init.
undo_stack_.AddItem(std::make_unique<UndoClear>());
if (!is_undo_cleared) {
  undo_stack_.GetLastAddItem()->SetUndoRemain(2);
}
if (auto* item = container.GetActiveItem(); item && item->IsEnabled()) {
  item->Process();
}
```
