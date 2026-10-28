---
name: pdfium/avoid-trivial-single-caller-helpers
description: Inline trivial single-caller helper functions and methods directly at the call site rather than extracting unnecessary private, file-static, or anonymous-namespace helpers
rubric: design
severity: nit
---

**Rule.** Avoid creating trivial single-caller helper functions—such as private
member methods (`*Internal()`, `*Impl()`), file-static functions, or
anonymous-namespace helper wrappers—for simple operations or one-line
expressions. Inline the logic directly at the call site (such as inside the
calling method or constructor initializer list) unless extraction provides
genuine reuse, isolates complex dependencies, or avoids template code bloat.

**Why.** Splitting a trivial 1–3 line expression, assertion, or transfer into a
separate private member helper or file-static function used by only one caller
introduces unnecessary indirection and boilerplate across header and
implementation files without providing reusability or binary-size benefit.
Inlining it simplifies the class and file interface, reduces indirection, and
keeps related logic self-contained.

## Examples

Bad:

```cpp
// Bad: Trivial private helper method for a single caller
template <typename T, typename... Args>
T& SetOwnedDelegate(Args&&... args) {
  auto delegate = std::make_unique<T>(std::forward<Args>(args)...);
  T& result = *delegate;
  SetOwnedDelegateInternal(std::move(delegate));
  return result;
}

void EmbedderTest::SetOwnedDelegateInternal(std::unique_ptr<Delegate> delegate) {
  CHECK(!owned_delegate_);
  owned_delegate_ = std::move(delegate);
  delegate_ = owned_delegate_.get();
}

// Bad: Anonymous namespace helper wrapper for a single call site
namespace {
ByteString GetStructElementType(const CPDF_StructTree* pTree,
                                const CPDF_Dictionary* pDict) {
  return pTree->GetRoleMapNameFor(pDict->GetNameFor("S"));
}
}  // namespace

CPDF_StructElement::CPDF_StructElement(const CPDF_StructTree* pTree,
                                       RetainPtr<const CPDF_Dictionary> pDict)
    : m_pTree(pTree),
      m_pDict(std::move(pDict)),
      m_Type(GetStructElementType(m_pTree.Get(), m_pDict.Get())) {}
```

Good:

```cpp
// Good: Inlined directly into caller
template <std::derived_from<Delegate> T, typename... Args>
T& SetOwnedDelegate(Args&&... args) {
  CHECK(!owned_delegate_);
  auto delegate = std::make_unique<T>(std::forward<Args>(args)...);
  T& result = *delegate;
  owned_delegate_ = std::move(delegate);
  delegate_ = owned_delegate_.get();
  return result;
}

// Good: Expression inlined directly at call site (e.g. constructor initializer list)
CPDF_StructElement::CPDF_StructElement(const CPDF_StructTree* pTree,
                                       RetainPtr<const CPDF_Dictionary> pDict)
    : m_pTree(pTree),
      m_pDict(std::move(pDict)),
      m_Type(m_pTree->GetRoleMapNameFor(m_pDict->GetNameFor("S"))) {}
```
