---
name: pdfium/delete-commented-out-code
description: Delete commented-out code, obsolete declarations, and scratch workarounds, and remove or rephrase temporary drafting notes from comments
rubric: readability
severity: should_fix
---

**Rule.** Do not leave commented-out code, obsolete functions or member
declarations, scratch expressions, disabled statements, or temporary drafting
notes and edit markers (such as `// Edited ...`, `// WIP`, `// Note to self`, or
informal `Remove later` notes) in source or header files. Completely delete
obsolete or unused code and scratch comments prior to landing, relying on
version control history rather than commented-out blocks. If a comment contains
drafting context, either delete it or expand it into a clear, audience-facing
explanation of intent. If tracking future follow-up work or improvements, use a
standard tracking TODO (e.g. `// TODO(crbug.com/...):`) instead of informal
scratchpad reminders.

**Why.** Commented-out code, obsolete declarations, cryptic drafting notes, and
informal scratchpad reminders add visual noise and create confusion for future
maintainers about whether code or notes are active, intended, or obsolete. They
lack compiler checks and bitrot over time. Version control preserves full
history for deleted code, while standard TODO comments with issue numbers
properly track future tasks.

## Examples

Bad:

```cpp
// 1. Commented-out scratch code, obsolete members, and informal reminders:
// FPDF_PAGE GetPage() { return m_page; }
for (auto it = widths.begin(); it != widths.end(); ++it) {
  // it->first - cid
  ProcessWidth(it->first, it->second);
}
// Remove later prior to landing.
EXPECT_FALSE(FPDFPageObj_SetIsActive(nullptr, false));

// 2. Personal drafting notes and edit markers:
// Edited blocking case
Extension* extension = GetExtension();
```

Good:

```cpp
// 1. Clean code without scratch statements or obsolete declarations:
for (auto it = widths.begin(); it != widths.end(); ++it) {
  ProcessWidth(it->first, it->second);
}
EXPECT_FALSE(FPDFPageObj_SetIsActive(nullptr, false));

// 2. Clean comment or audience-facing explanation:
// Handle blocking extension case.
Extension* extension = GetExtension();
```
