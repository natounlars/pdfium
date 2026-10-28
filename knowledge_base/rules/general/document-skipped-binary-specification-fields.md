---
name: pdfium/document-skipped-binary-specification-fields
description: When parsing binary streams, tables, or byte buffers and skipping unused fields via offset increments or skip methods, add a comment naming the bypassed specification fields
rubric: readability
severity: nit
---

**Rule.** When parsing binary streams, format tables, file structures, or byte
buffers and skipping over unused fields with pointer, offset, cursor, or span
increments (such as `+=` or `Skip()`/`Seek()` methods), add a comment naming the
specific specification field(s) being bypassed. Avoid bare byte increments or
skips without documenting what specification fields occupy the skipped bytes.

**Why.** Advancing binary stream pointers, buffer offsets, or cursors by raw
byte counts without context looks like arbitrary magic arithmetic and is
difficult to audit. Documenting the names of the specification fields being
skipped clarifies the structure layout and makes offset calculations easy to
verify and cross-reference against the format specification.

## Examples

Bad:

```cpp
// Bad: Advancing pointers or cursors past unused fields without naming the fields.
sp += 4;
script = ParseScript(&raw[GetUInt16(sp)]);

stream.Skip(4);
sys_record = ParseLangSys(&raw[GetUInt16(stream.position())]);
```

Good:

```cpp
// Good: Comments explicitly name the skipped specification fields.
// Skip over "ScriptTag" field.
sp += 4;
script = ParseScript(&raw[GetUInt16(sp)]);

// Skip over "LangSysTag" field.
stream.Skip(4);
sys_record = ParseLangSys(&raw[GetUInt16(stream.position())]);
```
