---
name: pdfium/core/preserve-gdi-device-capability-conditions-in-driver-creation
description: When refactoring Windows GDI render device and driver creation, preserve existing device capability (DT_*) and object type (OBJ_*) condition checks
rubric: correctness
severity: should_fix
---

**Rule.** When refactoring or consolidating Windows GDI render device and device
driver creation logic, preserve the existing GetDeviceCaps (DT_*) and
GetObjectType (OBJ_*) condition checks and mode dispatch paths. Do not omit or
alter capability flags (such as DT_CHARSTREAM or OBJ_ENHMETADC) unless an
intentional platform behavior change is explicitly required.

**Why.** Altering or omitting GDI device capability (DT_*) and device context
object type (OBJ_*) checks when initializing render devices can cause printers,
plotters, or enhanced metafile DCs to be misidentified as standard display
devices, breaking printing and metafile output on Windows.

## Examples

Bad:

```cpp
// Bad: Omits DT_CHARSTREAM and introduces unhandled OBJ_METADC.
int device_type = ::GetDeviceCaps(hdc, TECHNOLOGY);
int obj_type = ::GetObjectType(hdc);
bool is_printer = obj_type == OBJ_METADC || obj_type == OBJ_ENHMETADC ||
                  device_type == DT_RASPRINTER || device_type == DT_PLOTTER;
```

Good:

```cpp
// Good: Preserves exact GDI capability and object type dispatch conditions.
int device_type = ::GetDeviceCaps(hdc, TECHNOLOGY);
int obj_type = ::GetObjectType(hdc);
const bool use_printer =
    device_type == DT_RASPRINTER || device_type == DT_PLOTTER ||
    device_type == DT_CHARSTREAM || obj_type == OBJ_ENHMETADC;
```
