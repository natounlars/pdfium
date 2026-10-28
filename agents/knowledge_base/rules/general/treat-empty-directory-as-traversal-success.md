---
name: pdfium/treat-empty-directory-as-traversal-success
description: When implementing directory scanning or path traversal routines returning a boolean status, treat an accessible but empty directory as success rather than failure
rubric: correctness
severity: should_fix
---

**Rule.** When implementing directory scanning, folder enumeration, or file
traversal routines that return a boolean status, return true on successfully
scanning an accessible but empty directory. Do not return false or accumulate
match presence as traversal status when no entries match, as finding zero items
in an accessible directory is a valid empty state rather than an I/O or
traversal failure.

**Why.** Returning false when no items match conflates an empty directory with
an inaccessible path (such as failing to open the folder or lacking read
permissions). Treating empty folders as errors causes callers to fail or
misreport traversal errors when encountering valid empty directories.

## Examples

Bad:

```cpp
bool CFX_FolderFontInfo::ScanPath(CFX_FontMapper* mapper,
                                  const ByteString& path) {
  std::unique_ptr<FX_Folder> handle = FX_Folder::OpenFolder(path);
  if (!handle) {
    return false;
  }
  bool found_match = false;
  ByteString filename;
  bool is_folder = false;
  while (handle->GetNextFile(&filename, &is_folder)) {
    found_match |= is_folder ? ScanPath(mapper, path + "/" + filename)
                             : ScanFile(mapper, path + "/" + filename);
  }
  return found_match;
}
```

Good:

```cpp
bool CFX_FolderFontInfo::ScanPath(CFX_FontMapper* mapper,
                                  const ByteString& path) {
  std::unique_ptr<FX_Folder> handle = FX_Folder::OpenFolder(path);
  if (!handle) {
    return false;
  }
  ByteString filename;
  bool is_folder = false;
  while (handle->GetNextFile(&filename, &is_folder)) {
    is_folder ? ScanPath(mapper, path + "/" + filename)
              : ScanFile(mapper, path + "/" + filename);
  }
  return true;
}
```
