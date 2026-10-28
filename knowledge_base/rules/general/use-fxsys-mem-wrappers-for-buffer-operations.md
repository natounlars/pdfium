---
name: pdfium/use-fxsys-mem-wrappers-for-buffer-operations
description: Use FXSYS_mem wrappers only when raw memory buffers may be null with zero length; use standard C library functions directly when non-zero length is guaranteed
rubric: readability
severity: should_fix
---

**Rule.** When performing raw memory operations (copying, filling, moving,
comparing, or searching bytes or wide characters):
- Use PDFium's `FXSYS_mem*` / `FXSYS_wmem*` wrappers from `core/fxcrt/fx_memcpy_wrappers.h` (`FXSYS_memcpy`, `FXSYS_memset`, `FXSYS_memmove`, `FXSYS_memcmp`, `FXSYS_wmemcpy`, `FXSYS_wmemmove`, `FXSYS_wmemset`, `FXSYS_wmemcmp`, `FXSYS_memchr`, `FXSYS_wmemchr`) when source or destination pointers could be null or invalid with a length of zero, rather than raw C library functions or standard algorithms (`std::copy_n`, `std::fill_n`, `std::copy`, `std::fill`).
- Conversely, do not use `FXSYS_mem*` or `FXSYS_wmem*` wrappers when the byte or character count is guaranteed to be non-zero and pointers are valid; call standard C library functions (`memcpy`, `memmove`, `wmemmove`, `memset`, `memcmp`, `wmemcmp`, `memchr`, `wmemchr`, etc.) directly.

**Why.** Passing null or invalid pointers to standard C runtime memory functions
or standard library algorithms (such as `std::copy_n` or `std::fill_n`) invokes
undefined behavior in C and C++, even when the length or count is zero.
`FXSYS_mem*` wrappers safely guard against zero-length operations on null
pointers by early returning. However, when preceding logic or invariants already
guarantee valid non-null buffers and non-zero length, the wrapper's zero-length
check is redundant and direct standard C library calls are preferred for
clarity.

## Examples

Bad:

```cpp
// Bad: std::copy_n and std::fill_n invoke undefined behavior if buffers are null even with zero count:
std::fill_n(dest_buf, dest_pitch * height, 0);
for (int row = 0; row < height; ++row) {
  std::copy_n(src_buf + row * src_pitch, row_bytes,
              dest_buf + row * dest_pitch);
}

// Bad: Calling FXSYS_mem wrappers when buffers and non-zero length are already validated:
size_t chars_to_copy = old_length - removal_length + 1;
FXSYS_wmemmove(data_->string_ + index, data_->string_ + removal_length,
               chars_to_copy);
return other.m_pData->m_nDataLength == m_pData->m_nDataLength &&
       FXSYS_wmemcmp(other.m_pData->m_String, m_pData->m_String,
                     m_pData->m_nDataLength) == 0;
```

Good:

```cpp
// Good: FXSYS_memset and FXSYS_memcpy safely guard against null pointers when length is zero:
FXSYS_memset(dest_buf, 0, dest_pitch * height);
for (int row = 0; row < height; ++row) {
  FXSYS_memcpy(dest_buf + row * dest_pitch, src_buf + row * src_pitch,
               row_bytes);
}

// Good: Directly call standard C library functions when non-zero length is guaranteed:
size_t chars_to_copy = old_length - removal_length + 1;
wmemmove(data_->string_ + index, data_->string_ + removal_length,
         chars_to_copy);
return other.m_pData->m_nDataLength == m_pData->m_nDataLength &&
       wmemcmp(other.m_pData->m_String, m_pData->m_String,
               m_pData->m_nDataLength) == 0;
```
