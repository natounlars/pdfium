---
name: pdfium/test-reading-past-end-of-stream
description: When writing tests for stream, reader, or buffer classes, test reading past end-of-stream to verify read operations return zero bytes and preserve EOF state
rubric: testing
severity: should_fix
---

**Rule.** When adding unit or regression tests for stream, buffer, or reader
implementations, include test cases that attempt to read data after reaching the
end of the stream. Verify that post-EOF read operations safely return 0 bytes
(or an empty span) and that the stream remains in an end-of-stream state without
corrupting positions or crashing.

**Why.** Stream and reader implementations must be verified against boundary and
edge conditions. Testing read attempts past EOF ensures implementations handle
exhausted buffers gracefully by returning 0 or EOF status rather than wrapping
offsets, reading uninitialized memory, advancing positions past bounds, or
crashing.

## Examples

Bad:

```cpp
// Testing stream reading without checking past-EOF behavior:
EXPECT_EQ(stream.getPosition(), 5u);
EXPECT_TRUE(stream.isAtEnd());
```

Good:

```cpp
EXPECT_EQ(stream.getPosition(), 5u);
EXPECT_TRUE(stream.isAtEnd());

// Verify reading past EOF returns 0 and maintains end-of-stream state:
uint8_t buf[10] = {};
EXPECT_EQ(stream.read(buf, 2), 0u);
EXPECT_TRUE(stream.isAtEnd());
```
