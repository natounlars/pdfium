---
name: pdfium/avoid-duplicating-logic-across-related-getters
description: When implementing convenience getters or related accessors, delegate to baseline methods or primary parsing helpers instead of duplicating calculation, filtering, or parsing logic
rubric: design
severity: should_fix
---

**Rule.** Do not duplicate calculation, masking, filtering, or parsing logic
across related getter or accessor methods. Implement specialized accessors,
convenience getters, or override variants by delegating to baseline methods
(e.g., calling the primary extraction or parsing method like GetFont() in
GetFontSizeOrZero(), or GetUserPermissions() in GetPermissions()) or extracting
shared logic into a common helper.

**Why.** Duplicating calculation, bitmasking, filtering, or parsing logic across
related accessors and convenience getters increases maintenance overhead and
risks logic drift or subtle divergence when shared behavior or format handling
changes. Delegating between accessors or sharing a helper ensures a single
source of truth.

## Examples

Bad:

```cpp
// Variant 1: Duplicating bitmasking/calculation across related getters
uint32_t CPDF_SecurityHandler::GetPermissions() const {
  uint32_t dwPermission = m_bOwnerUnlocked ? 0xFFFFFFFF : m_Permissions;
  if (m_pEncryptDict &&
      m_pEncryptDict->GetByteStringFor("Filter") == "Standard") {
    dwPermission &= 0xFFFFFFFC;
    dwPermission |= 0xFFFFF0C0;
  }
  return dwPermission;
}

uint32_t CPDF_SecurityHandler::GetUserPermissions() const {
  uint32_t dwPermission = m_Permissions;
  if (m_pEncryptDict &&
      m_pEncryptDict->GetByteStringFor("Filter") == "Standard") {
    dwPermission &= 0xFFFFFFFC;
    dwPermission |= 0xFFFFF0C0;
  }
  return dwPermission;
}

// Variant 2: Re-parsing serialized data in convenience getters
float CPDF_DefaultAppearance::GetFontSizeOrZero() const {
  if (da_.IsEmpty()) {
    return 0;
  }
  CPDF_SimpleParser syntax(da_.AsStringView().unsigned_span());
  if (!FindTagParamFromStart(&syntax, "Tf", 2)) {
    return 0;
  }
  syntax.GetWord();  // Skip the font name.
  return StringToFloat(syntax.GetWord());
}
```

Good:

```cpp
// Variant 1: Delegate baseline calculation to related getter
uint32_t CPDF_SecurityHandler::GetPermissions() const {
  return m_bOwnerUnlocked ? 0xFFFFFFFF : GetUserPermissions();
}

uint32_t CPDF_SecurityHandler::GetUserPermissions() const {
  uint32_t dwPermission = m_Permissions;
  if (m_pEncryptDict &&
      m_pEncryptDict->GetByteStringFor("Filter") == "Standard") {
    dwPermission &= 0xFFFFFFFC;
    dwPermission |= 0xFFFFF0C0;
  }
  return dwPermission;
}

// Variant 2: Delegate to primary parsing helper
float CPDF_DefaultAppearance::GetFontSizeOrZero() const {
  auto maybe_font_name_and_size = GetFont();
  if (!maybe_font_name_and_size.has_value()) {
    return 0;
  }
  return maybe_font_name_and_size.value().size;
}
```
