---
name: pdfium/core/pass-exact-crypto-key-subspan
description: When passing a cryptographic key to CRYPT_AESSetKey from an oversized or composite buffer, pass an exact subspan of the required AES key size
rubric: correctness
severity: blocking
---

**Rule.** When initializing AES encryption or decryption with `CRYPT_AESSetKey`
using a key stored in an oversized or composite buffer (such as a buffer holding
a hash digest plus salt or validation data), slice and pass an explicit subspan
of the required AES key size (16, 24, or 32 bytes, e.g.
`pdfium::span(buf).first<32>()`) rather than passing the entire buffer.

**Why.** `CRYPT_AESSetKey` accepts a dynamic `pdfium::span<const uint8_t>` and
enforces valid AES key lengths (16, 24, or 32 bytes) with runtime `CHECK`
assertions. Passing an entire oversized buffer causes implicit conversion to a
span with the full buffer extent, triggering assertion failures or corrupting
key initialization.

## Examples

Bad:

```cpp
uint8_t digest[48];
// SHA-256 computed into first 32 bytes, salt in remaining 16 bytes.
CRYPT_AESSetKey(&aes, digest);
```

Good:

```cpp
uint8_t digest[48];
// SHA-256 computed into first 32 bytes, salt in remaining 16 bytes.
CRYPT_AESSetKey(&aes, pdfium::span(digest).first<32>());
```
