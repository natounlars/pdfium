---
name: pdfium/avoid-gratuitous-code-movement
description: When modifying or refactoring files, avoid gratuitously reordering existing functions or declarations, and move code directly to its final destination rather than temporary intermediate files
rubric: change_scope
severity: should_fix
---

**Rule.** Do not gratuitously move or reorder existing, unmodified function
definitions, helper declarations, or methods within a source or header file
unless required by order-of-declaration dependencies. Keep untouched code in its
original relative position to minimize diff churn and preserve git blame
history. Additionally, in multi-step refactorings, move constants, data tables,
or functions directly to their final intended file or class rather than
relocating them through temporary intermediate locations.

**Why.** Moving unmodified functions or declarations without dependency
requirements introduces artificial diff churn that obscures functional changes
during code review and pollutes git blame history, making it harder to trace
code origins. Passing code through intermediate files across multi-part CL
chains creates redundant review churn and unnecessary refactoring steps.

## Examples

Bad:

```cpp
// 1. Gratuitously reordering existing, unmodified functions/methods:
bool CFX_StandardFont::IsStandardFontName(const ByteString& name) { ... }
bool CFX_StandardFont::IsSymbolicFont(StandardFont font) { ... }
std::optional<CFX_StandardFont::StandardFont>
CFX_StandardFont::GetStandardFontIndex(const ByteString& name) { ... }

// 2. Moving data tables temporarily to an intermediate file during refactoring:
// core/fxge/cfx_fontmapper.cpp (intermediate location before cfx_standardfont.cpp)
constexpr std::array<pdfium::span<const uint8_t>, kNumStandardFonts>
    kFoxitFonts = {{ ... }};
```

Good:

```cpp
// 1. Keeping existing, unmodified functions/methods in their original relative positions:
std::optional<CFX_StandardFont::StandardFont>
CFX_StandardFont::GetStandardFontIndex(const ByteString& name) { ... }
bool CFX_StandardFont::IsStandardFontName(const ByteString& name) { ... }
bool CFX_StandardFont::IsSymbolicFont(StandardFont font) { ... }

// 2. Moving data tables directly to their final destination:
// core/fxge/cfx_standardfont.cpp (final destination)
constexpr std::array<pdfium::span<const uint8_t>, kNumStandardFonts>
    kFoxitFonts = {{ ... }};
```
