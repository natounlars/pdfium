---
name: pdfium/prefer-member-methods-to-preserve-private-accessors
description: Implement helper operations and queries on an object as member methods rather than exposing raw containers or low-level accessors to external helpers
rubric: design
severity: should_fix
---

**Rule.** Implement helper functions, queries, or inspections operating on an
object as member methods of the owning class when doing so keeps internal state,
container collections, or low-level accessors private. Do not expose raw member
containers (e.g., via `GetAll...()` getters) or internal helper methods on a
public class interface solely for external free functions to traverse, search,
or inspect.

**Why.** Exposing internal container references, pointers, or low-level helper
accessors leaks implementation details and breaks object encapsulation.
Implementing these operations as member methods preserves information hiding,
prevents lifetime and reference exposure issues, keeps public class interfaces
focused, and simplifies future internal refactoring.

## Examples

Bad:

```cpp
// Bad: Leaking raw container references or low-level accessors for external helpers:
const auto& all_ctms = m_pObjHolder->GetAllCTMs();
const CFX_Matrix ctm_start = GetCTMAtBeginningOfStream(all_ctms, dirty_stream);
const CFX_Matrix ctm_end = GetCTMAtEndOfStream(all_ctms, dirty_stream);

// In fx_font.h and cfx_face.h:
FontStyleInfo GetFontStyle(const RetainPtr<CFX_Face>& face);

class CFX_Face {
 public:
  // Low-level helper made public solely for external free function GetFontStyle().
  std::optional<std::array<uint8_t, 2>> GetOs2Panose();
};
```

Good:

```cpp
// Good: Encapsulating queries directly on the owning class as member methods:
const CFX_Matrix ctm_start = m_pObjHolder->GetCTMAtBeginningOfStream(dirty_stream);
const CFX_Matrix ctm_end = m_pObjHolder->GetCTMAtEndOfStream(dirty_stream);

// In cfx_face.h:
class CFX_Face {
 public:
  FontStyleInfo GetFontStyle();

 private:
  std::optional<std::array<uint8_t, 2>> GetOs2Panose();
};
```
