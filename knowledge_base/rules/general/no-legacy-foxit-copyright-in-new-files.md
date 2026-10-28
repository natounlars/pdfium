---
name: pdfium/no-legacy-foxit-copyright-in-new-files
description: When authoring new source files in PDFium, omit the legacy Foxit copyright notice and use only the standard PDFium BSD header.
rubric: readability
severity: should_fix
---

**Rule.** When creating new source files containing newly authored code, include
only the standard three-line PDFium BSD license header (`// Copyright $YEAR The
PDFium Authors...`). Do not include the legacy Foxit copyright notice (`//
Original code copyright 2014 Foxit Software Inc. ...`), which applies only to
code imported during the original 2014 open-source release or code extracted
from existing Foxit-authored files.

**Why.** New source files authored from scratch belong to The PDFium Authors and
require only the standard three-line BSD license header. Retaining or copying
the legacy Foxit copyright notice into newly authored files introduces
inaccurate historical copyright attribution.

## Examples

Bad:

```cpp
// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com
```

Good:

```cpp
// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
```
