---
name: pdfium/omit-redundant-fxcrt-namespace-qualification
description: When referencing symbols within their enclosing namespace, imported via using declarations, or core fxcrt types aliased globally (e.g., Mask, RetainPtr), omit redundant namespace qualifiers
rubric: readability
severity: should_fix
---

**Rule.** Do not qualify functions, types, constants, or variables with
redundant namespace prefixes (e.g., fxcrt::, pdfium::, testing::) when:
1. Referencing symbols from within their enclosing namespace or inner nested namespaces (e.g., using spanpos or ByteString inside namespace fxcrt).
2. Referencing core runtime types and containers exported to the global namespace from core/fxcrt/ via header aliases (such as Mask, RetainPtr, UnownedPtr, ObservedPtr, DataVector, FixedSizeDataVector, MaybeOwned, AutoRestorer, or BinaryBuffer).
3. An identifier has already been imported into the current scope via a local or file-level using declaration (e.g., using pdfium::kBlankPage612By792Png).

Rely on unqualified name lookup for symbols already visible in scope. Reserve explicit namespace qualification strictly for disambiguating conflicting symbols or referencing outer/sibling namespaces.

**Why.** Symbols declared in the enclosing namespace, exported as global aliases
from core headers, or imported via using declarations are already directly
visible through unqualified name lookup. Explicitly repeating namespace
qualifiers adds visual noise, bloats line length, and defeats the purpose of
local using declarations without providing semantic value or disambiguation.

## Examples

Bad:

```cpp
// Enclosing namespace scope:
namespace fxcrt {
void ByteString::Concat(ByteStringView str) {
  std::optional<size_t> pos =
      fxcrt::spanpos(m_pData->span().subspan(start), str.span());
  fxcrt::ByteString result;
}
}  // namespace fxcrt

// Globally aliased fxcrt core types:
fxcrt::Mask<CPWL_Wnd::Styles> dwFlags;
fxcrt::RetainPtr<CFX_DIBitmap> bitmap;
fxcrt::UnownedPtr<CPWL_Wnd> parent;
fxcrt::DataVector<uint8_t> buffer;

// Imported via using declaration:
using pdfium::kBlankPage612By792Png;
CompareBitmapToPng(page_bitmap.get(), pdfium::kBlankPage612By792Png);
```

Good:

```cpp
// Enclosing namespace scope:
namespace fxcrt {
void ByteString::Concat(ByteStringView str) {
  std::optional<size_t> pos =
      spanpos(m_pData->span().subspan(start), str.span());
  ByteString result;
}
}  // namespace fxcrt

// Globally aliased fxcrt core types:
Mask<CPWL_Wnd::Styles> dwFlags;
RetainPtr<CFX_DIBitmap> bitmap;
UnownedPtr<CPWL_Wnd> parent;
DataVector<uint8_t> buffer;

// Imported via using declaration:
using pdfium::kBlankPage612By792Png;
CompareBitmapToPng(page_bitmap.get(), kBlankPage612By792Png);
```
