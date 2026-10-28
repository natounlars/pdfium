---
name: pdfium/factor-repeated-paths-in-shell-scripts
description: When writing or modifying shell scripts, define named variables for repeated directory and file paths instead of duplicating hardcoded path strings across multiple commands
rubric: design
severity: nit
---

**Rule.** In shell scripts and test tooling, define descriptive variables for
repeated directory and file paths (such as build output directories, test asset
folders, and target device locations) and reuse them rather than duplicating
hardcoded path strings across multiple commands.

**Why.** Hardcoded path strings duplicated across multiple script commands
increase the risk of typos and make scripts brittle when build layouts, target
device paths, or test directories change. Centralizing paths in named variables
ensures consistency and simplifies configuration updates.

## Examples

Bad:

```cpp
adb push --sync out/Android/* /data/local/tmp/
adb push out/Android/pdfium_unittests__dist/pdfium_unittests /data/local/tmp/pdfium_unittests
adb push out/Android/pdfium_embeddertests__dist/pdfium_embeddertests /data/local/tmp/pdfium_embeddertests
adb shell /data/local/tmp/pdfium_unittests
```

Good:

```cpp
LOCAL_BUILD_DIR=out/Android
REMOTE_TMP_DIR=/data/local/tmp

adb push --sync ${LOCAL_BUILD_DIR}/* ${REMOTE_TMP_DIR}/
adb push ${LOCAL_BUILD_DIR}/pdfium_unittests__dist/pdfium_unittests ${REMOTE_TMP_DIR}/pdfium_unittests
adb push ${LOCAL_BUILD_DIR}/pdfium_embeddertests__dist/pdfium_embeddertests ${REMOTE_TMP_DIR}/pdfium_embeddertests
adb shell ${REMOTE_TMP_DIR}/pdfium_unittests
```
