---
name: pdfium/use-symmetrical-antonyms-for-complementary-methods
description: When naming complementary method or function pairs, use symmetrical antonyms (such as Set/Clear or Add/Remove) rather than mixing mismatched conventions
rubric: readability
severity: nit
---

**Rule.** Name complementary or inverse method and function pairs using direct,
symmetrical antonyms (such as `Set`/`Clear`, `Add`/`Remove`, `Show`/`Hide`,
`Enable`/`Disable`, or `Attach`/`Detach`). Avoid mixing asymmetric naming
conventions across paired operations (such as pairing `Set` with `Remove`, or
`Add` with `Delete`).

**Why.** Complementary API operations with symmetrical antonyms establish
intuitive, predictable interfaces. Mixing asymmetric naming conventions across
paired operations makes APIs harder to discover and navigate.

## Examples

Bad:

```cpp
// Asymmetric naming: 'Remove' paired with 'Set' instead of 'Clear'.
virtual void SetStates(Mask<WidgetState> states);
virtual void RemoveStates(Mask<WidgetState> states);

// Asymmetric naming: 'Delete' paired with 'Add' instead of 'Remove'.
void AddObserver(Observer* observer);
void DeleteObserver(Observer* observer);
```

Good:

```cpp
// Symmetrical antonym pair: Set / Clear for state flags.
virtual void SetStates(Mask<WidgetState> states);
virtual void ClearStates(Mask<WidgetState> states);

// Symmetrical antonym pair: Add / Remove for collections or observers.
void AddObserver(Observer* observer);
void RemoveObserver(Observer* observer);
```
