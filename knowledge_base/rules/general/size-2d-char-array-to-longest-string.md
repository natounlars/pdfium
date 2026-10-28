---
name: pdfium/size-2d-char-array-to-longest-string
description: When updating a 2D char array string table (const char[][N]), size the second dimension to the longest string plus null terminator rather than increasing it per element
rubric: readability
severity: should_fix
---

**Rule.** When defining or adding entries to a 2D character array string table
(such as const char kTable[][N]), size the second dimension N to the length of
the longest string plus null terminator (max_len + 1). Do not increase N when
adding new entries unless an added string exceeds the existing maximum length.

**Why.** In a 2D array const char table[][N], the element count is automatically
deduced from the initializer list, while N allocates a fixed buffer for every
entry. Increasing N unnecessarily wastes memory and binary size by adding
trailing padding bytes to all entries in the table.

## Examples

Bad:

```cpp
// BrotliDecode (12 chars + \0 = 13 bytes) added, but second dimension bumped from 16 to 18.
static const char kValidDecoders[][18] = {
    "FlateDecode",     "Fl",  "LZWDecode",      "LZW",
    "ASCII85Decode",   "A85", "ASCIIHexDecode", "AHx",
    "RunLengthDecode", "RL",  "BrotliDecode",   "BDC"};
```

Good:

```cpp
// The longest string "RunLengthDecode" is 16 bytes (with \0); BrotliDecode fits within 16.
static const char kValidDecoders[][16] = {
    "FlateDecode",     "Fl",  "LZWDecode",      "LZW",
    "ASCII85Decode",   "A85", "ASCIIHexDecode", "AHx",
    "RunLengthDecode", "RL",
#if defined(PDF_ENABLE_BROTLI)
    "BrotliDecode",    "BDC",
#endif
};
```
