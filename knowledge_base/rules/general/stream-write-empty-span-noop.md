---
name: pdfium/stream-write-empty-span-noop
description: When designing or calling stream and buffer write APIs, treat empty spans as successful no-ops and omit redundant empty checks at call sites
rubric: readability
severity: should_fix
---

**Rule.** Design stream and buffer write APIs (such as `WriteBlock()` or
`WriteSpan()`) to handle empty spans and zero-length buffers as successful
no-ops that return `true`. At call sites, pass spans and data buffers directly
to stream write methods without defensive pre-checks like `!data.empty()` or
`data.size() > 0`.

**Why.** Requiring non-empty inputs or failing on zero-length writes forces
callers across the codebase to duplicate defensive guards before every write
call. Treating empty inputs as successful no-ops simplifies call sites,
eliminates repetitive boilerplate, and aligns stream interfaces with standard
I/O buffer semantics.

## Examples

Bad:

```cpp
// Redundant pre-check at caller:
if (!data.empty() && !archive->WriteBlock(data)) {
  return false;
}

// Stream implementation failing on empty inputs:
bool MyStream::WriteBlock(pdfium::span<const uint8_t> buffer) {
  if (buffer.empty()) {
    return false;  // Should return true (no-op success)
  }
  return WriteRaw(buffer.data(), buffer.size());
}
```

Good:

```cpp
// Caller passes span directly:
if (!archive->WriteBlock(data)) {
  return false;
}

// Stream implementation succeeds on empty inputs:
bool MyStream::WriteBlock(pdfium::span<const uint8_t> buffer) {
  if (buffer.empty()) {
    return true;  // Graceful no-op
  }
  return WriteRaw(buffer.data(), buffer.size());
}
```
