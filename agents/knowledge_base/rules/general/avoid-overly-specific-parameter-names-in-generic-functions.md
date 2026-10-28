---
name: pdfium/avoid-overly-specific-parameter-names-in-generic-functions
description: When declaring parameters for functions that handle inputs generically without role distinctions, use generic parameter names instead of role-prefixed identifiers
rubric: readability
severity: nit
---

**Rule.** Do not use overly specific or role-prefixed parameter names (such as
user_password or read_buffer) in functions that operate generically without
distinguishing between roles, permissions, or variants. Use generic identifiers
(such as password or buffer) that accurately reflect the function's generic
interface contract.

**Why.** Role-specific parameter names in generic functions are misleading
because they imply specialized role-based handling or restrictions where none
exist, confusing callers and maintainers about the function's actual contract.

## Examples

Bad:

```cpp
// Misleading role-specific parameter name in a generic handler interface.
void CPDF_SecurityHandler::OnCreate(CPDF_Dictionary* pEncryptDict,
                                    const CPDF_Array* pIdArray,
                                    const ByteString& user_password);
```

Good:

```cpp
// Generic parameter name reflects that the function handles any password.
void CPDF_SecurityHandler::OnCreate(CPDF_Dictionary* pEncryptDict,
                                    const CPDF_Array* pIdArray,
                                    const ByteString& password);
```
