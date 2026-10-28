---
name: pdfium/preserve-explanatory-comments-during-refactoring
description: When refactoring, restructuring, or modernizing code, preserve existing inline comments documenting non-obvious assertions, invariants, ordering dependencies, build-flag assumptions, lifetime/buffer safety, or constructor rationales
rubric: readability
severity: should_fix
---

**Rule.** When refactoring, moving, modernizing, or restructuring code—such as
modifying functions and classes, migrating `#define` constants to `enum class`
or `constexpr`, updating lifecycle routines (init/teardown sequences), or moving
assertions from test helpers to callers—preserve existing inline comments that
document critical context. This includes comments explaining non-obvious
assertions or preconditions, format guarantees, lifetime and buffer safety
properties (such as clarifying that a callee parses or copies data rather than
holding pointers into temporary spans), private constructor bare-`new`
rationales (e.g., `// Private ctor.` on `pdfium::WrapRetain(new T(...))` or
`pdfium::WrapUnique(new T(...))`), build-configuration constraints (such as
Skia-only `#if defined(...)` or `BUILDFLAG` dependencies), sequence/ordering
invariants (such as reverse-order teardown reminders), and test rationales.
Update or adapt comment phrasing and placement if needed to match the new
structure, but do not silently remove explanatory comments unless the underlying
assumption or invariant no longer holds.

**Why.** Explanatory comments on assertions, buffer spans, bare `new`
allocations for private constructors, build-flag dependencies, teardown
sequences, and test conditions provide essential domain knowledge and intent
that cannot be deduced from code structure alone. Silently removing these
comments during refactoring or modernization loses institutional knowledge,
obscures subtle constraints for future maintainers, and increases the risk of
regressions such as inadvertent reordering, lifetime misuse, or breaking
build-specific assumptions.

## Examples

Bad:

```cpp
// Dropping assertion and private constructor rationales:
bool CFX_AggDeviceDriver::RenderCapByteMaskOutput() const {
  CHECK_NE(bitmap_->GetBPP(), 1);
  return bitmap_->IsMaskFormat();
}
RetainPtr<CFX_Face> face = pdfium::WrapRetain(
    new CFX_Face(std::move(cache_entry), std::move(font_stream)));

// Dropping build-flag assumption when modernizing enum:
enum class RenderCapsFlag : int {
  kByteMaskOutput = 0x40,
#if defined(PDF_USE_SKIA)
  kFillStrokePath = 0x80,
#endif
};

// Dropping teardown sequence invariant during lifecycle cleanup:
FPDF_EXPORT void FPDF_CALLCONV FPDF_DestroyLibrary() {
  IJS_Runtime::Destroy();
  CFX_GEModule::Destroy();
}

// Dropping test rationale when refactoring assertion to call site:
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_SUBSET_NEW_FONTS));
```

Good:

```cpp
// Retaining assertion and private constructor rationales:
bool CFX_AggDeviceDriver::RenderCapByteMaskOutput() const {
  CHECK_NE(bitmap_->GetBPP(), 1);  // Matches format CHECKs in the ctor.
  return bitmap_->IsMaskFormat();
}
// Private ctor.
RetainPtr<CFX_Face> face = pdfium::WrapRetain(
    new CFX_Face(std::move(cache_entry), std::move(font_stream)));

// Retaining build-flag assumption when modernizing enum:
enum class RenderCapsFlag : int {
  kByteMaskOutput = 0x40,
// Assuming these are Skia-only for now. If this assumption changes, update both
// the #if logic here, as well as the callsites that check these capabilities.
#if defined(PDF_USE_SKIA)
  kFillStrokePath = 0x80,
#endif
};

// Retaining teardown sequence invariant during lifecycle cleanup:
FPDF_EXPORT void FPDF_CALLCONV FPDF_DestroyLibrary() {
  // Note: we teardown/destroy things in reverse order.
  IJS_Runtime::Destroy();
  CFX_GEModule::Destroy();
}

// Retaining test rationale when refactoring assertion to call site:
// Verify file size increase is smaller since text only contains a subset.
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_SUBSET_NEW_FONTS));
```
