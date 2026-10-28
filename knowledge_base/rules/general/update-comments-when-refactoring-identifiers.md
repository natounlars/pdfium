---
name: pdfium/update-comments-when-refactoring-identifiers
description: When declaring or refactoring code, keep comments and doc comments synchronized with updated identifiers, parameters, ordering, ownership, and file references
rubric: readability
severity: should_fix
---

**Rule.** When writing, refactoring, or moving code, declarations, and
constants, ensure accompanying comments and doc comments remain fully
synchronized with current code:
- **Parameter names and ordering:** Enclose referenced parameter names in backticks (e.g., `param`) and keep their names and sequential order matched to the function signature.
- **Return types and ownership semantics:** Accurately describe return values and ownership/lifetime contracts (such as switching between raw pointers and smart pointers like `RetainPtr<T>` or `std::unique_ptr<T>`, or retained vs. unowned objects).
- **Refactored, renamed, and deleted identifiers:** When renaming, relocating, or deleting variables, functions, methods, parameters, member fields, or constants, update or remove comments referencing obsolete symbols.
- **Stale file location references:** Remove or update parenthetical file paths or obsolete header/source references (e.g., `(foo.cc)`) when declarations or constants are relocated.
- **Function-to-method conversions:** When converting standalone functions to class member methods, update references to removed object parameters to refer to `this` or member fields.

**Why.** Stale comments, obsolete identifier names, and desynchronized doc
comments mislead callers, obscure actual data flow and API contracts, and
misrepresent lifetime or ownership obligations. Inaccurate symbol names or
missing backticks break automated cross-reference linking and symbol search in
code navigation tools (such as Codesearch). Outdated source file references
cause confusion when code has moved. Maintaining exact alignment between
comments and code signatures reduces cognitive friction and prevents integration
errors.

## Examples

Bad:

```cpp
// Variant 1: Stale parameter name and order in doc comment
// Adds the characters used in `text` with `font` to `dest_candidate`.
void AddUsedText(SubsetCandidate& candidate,
                 const CPDF_TextObject* text,
                 CPDF_Font* font);

// Variant 2: Obsolete identifier and stale file path reference
// items must be at least `kMinEditUndoMaxItems` (cpwl_edit_impl.cc) since
// CPWL_EditImpl::ReplaceSelection() inserts that many items into the queue.
void SetMaxUndoItemsForTest(size_t items);

// Variant 3: Outdated return ownership semantics
// Creates a new object and returns an unowned pointer to it.
template <typename T, typename... Args>
RetainPtr<T> NewIndirect(Args&&... args);

// Variant 4: Stale parameter reference after refactoring to member method
// If `subst_font` is "Book", match the weight descriptor from the font.
bool CFX_SubstFont::MatchFont(const ByteString& base_font_name);
```

Good:

```cpp
// Variant 1: Synchronized parameter names and sequential order
// Adds the characters used in `text` with `font` to `candidate`.
void AddUsedText(const CPDF_TextObject* text,
                 CPDF_Font* font,
                 SubsetCandidate& candidate);

// Variant 2: Updated identifier without stale file path reference
// items must be at least `kMinEditUndoMaxItems` since
// CPWL_EditImpl::ReplaceSelection() inserts that many items into the queue.
void SetMaxUndoItemsForTest(size_t items);

// Variant 3: Updated ownership contract matching RetainPtr<T>
// Creates a new object and returns a retained pointer to it.
template <typename T, typename... Args>
RetainPtr<T> NewIndirect(Args&&... args);

// Variant 4: Updated reference to `this` for member method
// If `this` is "Book", match the weight descriptor from the font.
bool CFX_SubstFont::MatchFont(const ByteString& base_font_name);
```
