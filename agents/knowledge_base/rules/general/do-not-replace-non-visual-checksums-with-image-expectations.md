---
name: pdfium/do-not-replace-non-visual-checksums-with-image-expectations
description: When verifying non-visual data payloads in embedder tests, retain data hashes or byte comparisons and do not mark them for replacement with image expectations
rubric: readability
severity: nit
---

**Rule.** In embedder tests, do not mark non-visual data payload checksums (such
as XFA XML packets, metadata, or attachment stream hashes) for replacement with
image expectations, and do not replace data verification with image comparisons.
Reserve image expectations and pixel comparisons for visual bitmap or page
rendering outputs, and verify non-visual byte streams using cryptographic hashes
(such as `GenerateMD5Base16()`) or direct byte comparisons.

**Why.** Image expectations (golden PNG comparisons) verify visual rendering
output from page or bitmap rasterization. Raw data payloads like XFA XML streams
or attachments contain non-visual bytes where cryptographic hashes or buffer
comparisons are the correct, deterministic verification method; marking them for
replacement with images is misleading and technically inapplicable.

## Examples

Bad:

```cpp
  // TODO: Replace these checksums with images.
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));
  std::vector<uint8_t> data_buffer = GetXFAData(doc());
  EXPECT_EQ(testcase.content_checksum, GenerateMD5Base16(data_buffer));
```

Good:

```cpp
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));
  std::vector<uint8_t> data_buffer = GetXFAData(doc());
  // Verify non-visual raw data streams via cryptographic hash or byte comparison.
  EXPECT_EQ(testcase.content_checksum, GenerateMD5Base16(data_buffer));
```
