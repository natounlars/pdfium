---
name: pdfium/define-functions-in-matching-source-files
description: When defining out-of-line functions or class member methods declared in a header, place definitions in the matching-named source file rather than unrelated files
rubric: design
severity: should_fix
---

**Rule.** Define out-of-line free functions and member methods in the dedicated
source file (.cpp or .cc) that directly corresponds to the header file (.h)
where they are declared (e.g., foo.cpp for declarations in foo.h). Create the
matching source file and register it in BUILD.gn if it does not already exist,
rather than bundling implementations into an existing, differently-named source
file.

**Why.** Placing out-of-line function, class, or struct definitions in unrelated
or adjacent source files obscures symbol locations, breaks the standard 1:1
mapping between headers and source files, and complicates symbol lookups, code
navigation, and translation unit dependency tracking.

## Examples

Bad:

```cpp
// In fxjs/xfa/cfxjse_context.cpp (while declared in fxjs/xfa/fxjse.h):
void FXJSE_ThrowMessage(v8::Isolate* pIsolate, ByteStringView utf8Message) {
  DCHECK(pIsolate);
  CFXJSE_ScopeUtil_IsolateHandleRootContext scope(pIsolate);
  v8::Local<v8::String> hMessage = fxv8::NewStringHelper(pIsolate, utf8Message);
  v8::Local<v8::Value> hError = v8::Exception::Error(hMessage);
  pIsolate->ThrowException(hError);
}

// In core/fpdfdoc/cpvt_wordinfo.cpp (while declared in cpvt_word.h):
CPVT_Word::CPVT_Word() = default;
CPVT_Word::CPVT_Word(const CPVT_Word&) = default;
CPVT_Word& CPVT_Word::operator=(const CPVT_Word&) = default;
CPVT_Word::~CPVT_Word() = default;
```

Good:

```cpp
// In fxjs/xfa/fxjse.cpp (matching fxjs/xfa/fxjse.h):
void FXJSE_ThrowMessage(v8::Isolate* pIsolate, ByteStringView utf8Message) {
  DCHECK(pIsolate);
  CFXJSE_ScopeUtil_IsolateHandleRootContext scope(pIsolate);
  v8::Local<v8::String> hMessage = fxv8::NewStringHelper(pIsolate, utf8Message);
  v8::Local<v8::Value> hError = v8::Exception::Error(hMessage);
  pIsolate->ThrowException(hError);
}

// In core/fpdfdoc/cpvt_word.cpp (matching cpvt_word.h, registered in BUILD.gn):
#include "core/fpdfdoc/cpvt_word.h"

CPVT_Word::CPVT_Word() = default;
CPVT_Word::CPVT_Word(const CPVT_Word&) = default;
CPVT_Word& CPVT_Word::operator=(const CPVT_Word&) = default;
CPVT_Word::~CPVT_Word() = default;
```
