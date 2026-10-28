---
name: pdfium/document-manual-dependency-roll-changes-in-commit-message
description: When modifying build targets, dependency configurations, or migrating source lists, describe manual changes, non-1:1 discrepancies, and upstream references in the commit message
rubric: readability
severity: should_fix
---

**Rule.** When a dependency roll or build-configuration CL includes manual
adjustments beyond an automated roll—such as updating build targets, source
lists, or configuration files—describe those changes in the commit message body
and reference any corresponding upstream (e.g., Chromium) CL or commit.
Additionally, when refactoring build targets or migrating manual file lists to
shared variables or filegroups where mappings are not an exact 1:1 match,
explain the rationale in the commit description and note any introduced
discrepancies, such as added or dropped sources and headers.

**Why.** Automated dependency rolls only document commit hashes, and filegroup
migrations can silently alter compiled source lists. Explaining manual build
adjustments, upstream references, and non-1:1 discrepancies in the commit
description allows reviewers to verify that build differences are intentional
and safe, and preserves context for future maintainers.

## Examples

Bad:

```cpp
# Manual build changes in dependency roll omitted:
Roll third_party/skia/ b5f614a85..0a253625a (334 commits)

Created with:
  roll-dep third_party/skia

# Discrepancies and rationale omitted when migrating file lists:
Update skia/BUILD.gn to use gni filegroups for font port files
```

Good:

```cpp
# Documented manual build changes and referenced upstream CL:
Roll third_party/skia/ b5f614a85..0a253625a (334 commits)

Created with:
  roll-dep third_party/skia

Remove skia_needs_sksl_sources and skia_colorfilters_sksl_sources from
sources, just like in crrev.com/1186231 for Chromium's skia/BUILD.gn.

# Documented rationale and non-1:1 source discrepancies:
Update skia/BUILD.gn to use gni filegroups for font port files

The explicit lists of port files declared here could become out of sync
with the files declared in the Skia repo. Switching to Skia's gni port
variables corrects discrepancies, such as dropping
SkFontMgr_android_factory.cpp and adding several missing header files.
```
