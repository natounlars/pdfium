---
name: pdfium/use-fallthrough-for-case-specific-setup
description: When a switch case requires specific preprocessing before shared logic, use a separate case label with [[fallthrough]]; instead of re-testing conditions inside grouped cases
rubric: readability
severity: nit
---

**Rule.** When one switch case requires specific preprocessing or state
adjustments before executing logic shared with subsequent cases, place the
case-specific logic under its own `case` label and explicitly end it with
`[[fallthrough]];`. Do not group case labels together and redundantly re-test
the switched value or condition inside an `if` block.

**Why.** Re-testing the switched enum or condition inside grouped case blocks is
redundant and obscures control flow. Separating the case-specific setup into its
own label and explicitly annotating fallthrough with `[[fallthrough]];`
leverages switch dispatch cleanly and makes the execution path clear.

## Examples

Bad:

```cpp
case FXDIB_Format::kRgb32:
case FXDIB_Format::kArgb: {
  if (CFX_DefaultRenderDevice::UseSkiaRenderer() &&
      FXDIB_Format::kRgb32 == GetFormat()) {
    color |= 0xFF000000;
  }
  for (int row = 0; row < m_Height; row++) {
    fxcrt::Fill(GetWritableScanlineAs<uint32_t>(row), color);
  }
  break;
}
```

Good:

```cpp
case FXDIB_Format::kRgb32:
  if (CFX_DefaultRenderDevice::UseSkiaRenderer()) {
    color |= 0xFF000000;
  }
  [[fallthrough]];
case FXDIB_Format::kArgb:
  for (int row = 0; row < m_Height; row++) {
    fxcrt::Fill(GetWritableScanlineAs<uint32_t>(row), color);
  }
  break;
```
