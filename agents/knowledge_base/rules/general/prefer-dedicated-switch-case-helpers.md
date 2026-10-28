---
name: pdfium/prefer-dedicated-switch-case-helpers
description: When extracting helper methods for branches of a switch statement, create dedicated handlers for each case instead of a combined helper that re-checks conditions
rubric: design
severity: should_fix
---

**Rule.** When extracting helper methods for branches of a switch statement or
dispatch table, create dedicated single-purpose helper methods for each distinct
case. Do not group multiple cases into a combined helper that re-inspects the
dispatch condition or token via if/else branches.

**Why.** Multiplexing distinct dispatch cases into a single helper forces
redundant branching on conditions already differentiated by the caller's switch
statement, obfuscates control flow, and reduces helper cohesion compared to
dedicated single-purpose handlers.

## Examples

Bad:

```cpp
switch (start_char.value()) {
  case '<':
  case '>':
    return HandleAngleBrackets();
}

ByteStringView CPDF_SimpleParser::HandleAngleBrackets() {
  if (data_[cur_position_ - 1] == '<') {
    return ProcessBeginBracket();
  }
  return ProcessEndBracket();
}
```

Good:

```cpp
switch (start_char.value()) {
  case '<':
    return HandleBeginAngleBracket();
  case '>':
    return HandleEndAngleBracket();
}

ByteStringView CPDF_SimpleParser::HandleBeginAngleBracket() {
  return ProcessBeginBracket();
}

ByteStringView CPDF_SimpleParser::HandleEndAngleBracket() {
  return ProcessEndBracket();
}
```
