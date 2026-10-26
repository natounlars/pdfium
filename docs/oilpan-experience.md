# Adopting Oilpan Outside Blink: PDFium's GC Migration Experience
*A Case Study in Embedding V8's `cppgc` Without the Blink Framework*

[TOC]

## Executive Abstract

When modernizing PDFium's XFA (XML Forms Architecture) engine, migrating from
complex manual lifetime management (`UnownedPtr`, `RetainPtr`, raw pointers) to
Oilpan (`cppgc`) was essential to eliminate chronic Use-After-Free (UAF)
vulnerabilities and manage cyclic DOM-to-V8 references.

However, adopting `cppgc` outside of Blink presents unique architectural
hurdles. Blink relies on an extensive ecosystem of Clang plugins, unified stack
scanners, and specialized heap collections (`HeapVector`, `HeapHashMap`). In a
leaner embedder like PDFium, standard library containers (`std::vector`,
`std::map`), unmanaged stack frames, and re-entrant JavaScript evaluation
create subtle failure modes.

This document chronicles the fundamental problems encountered, why conventional
GC assumptions fail in an embedder, and the novel architectural workarounds
developed to ensure safety and performance.

---

## Presentation Outline

### Slide 1: Title & Overview

**Adopting Oilpan Outside Blink: The Hard Lessons of Integrating `cppgc` in
PDFium**

* **Context**: Migrating PDFium's XFA DOM engine to V8's `cppgc` (Oilpan).
* **The Promise**: Automated cycle collection, unified V8-C++ heap, elimination
  of manual lifetime hazards.
* **The Reality**: Oilpan was designed inside Blink; running it standalone in a
  lean C++ codebase exposes sharp edges.
* **Key Topics**:
  1. The Stack Scanning Dilemma & Partially-Constructed Objects
  2. The STL Container Disconnect (Out-of-Line Memory vs. Tracing)
  3. Re-entrant JavaScript & Surprise Garbage Collections
  4. The Stack `Persistent<T>` Anti-Pattern and The `GCed<Container>` Solution
  5. Marking & Sweeping Configurations

> **Speaker Note**: Introduce PDFium and XFA. Explain that XFA is a dynamic
> XML-based template language with complex bidirectional graphs and embedded
> JavaScript.

---

### Slide 2: The Architectural Motivation

**Why Oilpan in PDFium?**

```
+--------------------+      Cross-Heap Cycles       +--------------------+
|    V8 Engine       | <==========================> |    XFA C++ DOM     |
|  (JS Peer Object)  |                              |    (CXFA_Node)     |
+--------------------+                              +---------+----------+
                                                              |
                                                     Parent / | Child /
                                                     Sibling  | Sibling
                                                              v
                                                    +---------+----------+
                                                    |    Related Node    |
                                                    |    (CXFA_Node)     |
                                                    +--------------------+
```

* **Cyclic Ownership**: Parent nodes point to children, children point to
  parents, siblings point to each other.
* **Cross-Heap Reference Cycles**: V8 JavaScript wrappers hold C++ DOM nodes;
  C++ DOM nodes hold V8 scripts and wrapper handles.
* **The Legacy Failure Mode**: Manual reference counting (`RetainPtr`) leaked
  cycles. Raw pointers and `UnownedPtr` risked Use-After-Free (UAF) when scripts
  detached DOM subtrees.
* **The Goal**: A single tracing garbage collector unifying V8 and C++
  lifetimes.

> **Speaker Note**: Emphasize that ref-counting cannot cleanly handle dynamic
> DOM cycles with JavaScript scripting without leaking or dangling.

---

### Slide 3: The Fork in the Road: Standalone vs. Blink

**The Blink Ecosystem vs. PDFium Reality**

| Capability | Chromium / Blink | Standalone Embedder |
| :--- | :--- | :--- |
| **Collections** | `HeapVector`, `HeapHashMap` | STL (`std::vector`, etc.) |
| **Tooling** | Custom Clang plugins | Basic `blink-gc` plugin rules |
| **Stack Scan** | PushAllRegisters / Precise scan | Embedder stack scanning |
| **Heap Cage** | Unified caged memory layout | Standalone or `v8::CppHeap` |
| **Threading** | Blink-managed with Safepoints | Single-threaded or embedder |

* **The Core Problem**: Blink's containers are allocated inside the GC cage with
  custom headers. PDFium relies on standard library containers that allocate on
  the system `malloc` heap.

> **Speaker Note**: Highlight that Blink's Oilpan is an entire ecosystem of
> customized data structures, not just an execution engine.

---

### Slide 4: The Core Hazard: Conservative Stack Scanning

**What Happens During Stack Scanning?**

* In an ideal GC environment, `kConservativeStackScan` scans the native C++ call
  stack for pointers, treating them as roots.
* **The Constructor Conundrum**:
  1. An object `T` is allocated via `cppgc::MakeGarbageCollected<T>()`.
  2. While `T`'s constructor is executing on the stack, an allocation triggers
     garbage collection.
  3. The GC scans the stack and finds the partially-constructed instance of `T`.
* **The Crash**:
  * The GC attempts to trace the object by calling `T::Trace(Visitor*)`.
  * `T`'s vtable may not be initialized yet!
  * `T`'s member fields may be uninitialized garbage pointers!
  * Dereferencing uninitialized fields in `Trace()` causes immediate crashes.

> **Speaker Note**: Walk through the sequence of events when a nested allocation
> triggers GC inside a constructor.

---

### Slide 5: How cppgc Attempts to Evade the Trap

**The In-Construction Bit & Payload Fallback**

```
                Stack Scan finds Pointer
                           |
                           v
          +----------------------------------+
          | HeapObjectHeader:                |
          | IsInConstruction()?              |
          +-----------------+----------------+
                            |
           +----------------+----------------+
           |                                 |
           | No                              | Yes
           v                                 v
+----------------------+         +------------------------+
| Invoke Virtual       |         | Bypass Trace()!        |
| Trace(Visitor*)      |         +-----------+------------+
+----------------------+                     |
                                             v
                                 +------------------------+
                                 | Conservative Payload   |
                                 | Scan (Words in Object) |
                                 +------------------------+
```

* `cppgc` tracks object lifecycle using `HeapObjectHeader`:
  * During allocation, `kFullyConstructedBitMask` is clear
    (`IsInConstruction() == true`).
  * Only when the constructor successfully returns does `cppgc` mark it as fully
    constructed.
* If a GC occurs while the bit is set:
  * `cppgc` refuses to call virtual `Trace()`.
  * Instead, it scans the object's inline memory footprint word-by-word as
    conservative pointers.

> **Speaker Note**: Explain that this fallback works reliably only if all
> pointers are stored inline in the object.

---

### Slide 6: The Fatal Collision: STL Meets Oilpan

**Why the Fallback Fails for Standard C++ Containers**

```
Inline Object Footprint (sizeof(std::vector))
+---------------------+---------------------+---------------------+
|    begin_pointer    |     end_pointer     |  capacity_pointer   |
+----------+----------+---------------------+---------------------+
           |
           | Points to off-heap buffer (malloc heap)
           v
+---------------------+---------------------+---------------------+
|   Member<ChildA>    |   Member<ChildB>    |   (Uninitialized)   |
+---------------------+---------------------+---------------------+
           ^
           +-- Lacks HeapObjectHeader! Outside cppgc caged heap!
```

* **The STL Reality**:
  1. Standard containers (`std::vector`, `std::map`, `std::list`) allocate their
     backing stores out-of-line via `malloc`.
  2. Out-of-line malloc buffers do not have `HeapObjectHeader` metadata.
  3. Conservative payload scanning only scans the inline pointers (`begin`,
     `end`, `capacity`); it does not follow arbitrary `malloc` pointers into
     non-GC heaps.
  4. Any `Member<T>` stored inside an STL container is missed during
     conservative fallback.
  5. Furthermore, calling `Trace()` on an unconstructed STL container
     dereferences garbage pointers.
* **The Decision**: `cppgc::Heap::StackSupport::kNoConservativeStackScan`
  must be enforced.

> **Speaker Note**: This is the crux of the technical incompatibility: standard
> library containers do not participate in Oilpan's object header tracking.

---

### Slide 7: The Consequence: Naked Stack Locals & Re-entrant JS

**The Vulnerability: Synchronous JS Execution**

* Without conservative stack scanning, stack-local pointers are completely
  invisible to the garbage collector.
* Consider XFA DOM Tree merging (`CXFA_Document::DoProtoMerge`):
  ```cpp
  std::map<uint32_t, CXFA_Node*> local_merge_map;
  std::vector<CXFA_Node*> local_nodes;
  // ... populate map and vector ...

  // Script evaluation occurs:
  pDoc->ResolveSOMExpression("usehref", ...); // Triggers JS execution!
  ```
* **The Attack Chain**:
  1. Synchronous JavaScript executes inside `ResolveSOMExpression`.
  2. The script manipulates the DOM or triggers GC (`gc()`).
  3. Because `local_nodes` and `local_merge_map` reside on the stack and hold
     raw pointers, the referenced nodes have no GC roots.
  4. The GC collects and frees the nodes.
  5. `DoProtoMerge` resumes, dereferencing the freed nodes ->
     **Use-After-Free (UAF)**.

> **Speaker Note**: Re-entrant JS execution turns simple stack locals into
> critical security bugs.

---

### Slide 8: The Anti-Pattern Dilemma

**Holding `cppgc::Persistent<T>` on the Stack**

* **What is `Persistent<T>`?**
  * An explicit GC root handle.
  * Informs cppgc not to collect the target object until the handle is
    destroyed.
* **The Dilemma**:
  * In GC design, holding `Persistent<T>` on the stack is an **anti-pattern**.
  * `Persistent<T>` allocates a node in the global GC root set (requiring lock
    acquisition or linked list updates).
  * In a container with 10,000 items:
    ```cpp
    // 10,000 global GC roots!
    std::vector<cppgc::Persistent<CXFA_Node>> stack_vector;
    ```
  * Massive registration/deregistration churn on every function entry and exit.
  * Multi-millisecond GC pause time spikes scanning thousands of transient
    roots.

> **Speaker Note**: Leaving pointers unrooted causes UAF, but creating
> individual Persistent handles for every element causes performance
> degradation.

---

### Slide 9: The Solution: GC-Managed Container Wrappers

**The Indirection Architecture (`fxjs/gc/containers.h`)**

```
+-------------------------------------------------------------+
| C++ Stack Frame                                             |
|   cppgc::Persistent<fxgc::GCedVector<CXFA_Node>>            |
+------------------------------+------------------------------+
                               |
                               | (1 Single Persistent Root)
                               v
+-------------------------------------------------------------+
| fxgc::GCedVector<CXFA_Node> (On-Heap GC Object)             |
|   std::vector<cppgc::Member<CXFA_Node>> storage             |
+----------+-------------------+-------------------+----------+
           |                   |                   |
           |                   |                   | (Traced via Member)
           v                   v                   v
    +-------------+     +-------------+     +-------------+
    | CXFA_Node 1 |     | CXFA_Node 2 |     | CXFA_Node 3 |
    +-------------+     +-------------+     +-------------+
```

* **The Design**:
  * Instead of wrapping each element in `Persistent<T>`, wrap the *entire
    container* in a garbage-collected object:
    `GCedVector<T>`, `GCedSet<T>`, `GCedList<T>`, `GCedMap<K, V>`.
  * The stack frame holds **a single** `cppgc::Persistent<GCedVector<T>>`.
  * One single GC root registration protects $N$ elements.

> **Speaker Note**: Explain how the indirection converts an $O(N)$ root overhead
> problem into an $O(1)$ root operation.

---

### Slide 10: Implementation Details: `fxjs/gc/containers.h`

**Type-Safe Container Wrappers with Minimal Boilerplate**

```cpp
namespace fxgc {

namespace internal {
template <typename T>
using MemberIfNeeded =
    std::conditional_t<cppgc::IsGarbageCollectedOrMixinTypeV<T>,
                       cppgc::Member<T>,
                       T>;
}  // namespace internal

template <typename T>
class GCedVector final : public cppgc::GarbageCollected<GCedVector<T>> {
 public:
  template <typename V = cppgc::Visitor>
  void Trace(V* visitor) const {
    ContainerTrace(visitor, storage);
  }

  // Public storage eliminates forwarding boilerplate.
  std::vector<internal::MemberIfNeeded<T>> storage;
};

}  // namespace fxgc
```

* **Key Mechanisms**:
  1. `MemberIfNeeded<T>`: Automatically applies `cppgc::Member<T>` to GC types,
     leaving primitive keys and values unmodified.
  2. Public `.storage`: Direct STL access without hundreds of pass-through
     methods.
  3. `ContainerTrace`: Reuses verified container traversal templates.

> **Speaker Note**: Walk through the template meta-programming and why making
> `storage` public was chosen to preserve STL ergonomics.

---

### Slide 11: Real-World Adoption: `DoProtoMerge`

**Before vs. After in PDFium's Parser**

#### Before (UAF Vulnerability):
```cpp
void CXFA_Document::DoProtoMerge() {
  std::map<uint32_t, CXFA_Node*> rgMergeXFANodeMap;
  std::vector<CXFA_Node*> rgXFANodeVector;
  // ... Re-entrant JS execution frees nodes ...
  // rgXFANodeVector now contains dangling pointers!
}
```

#### After (Safe & High Performance):
```cpp
void CXFA_Document::DoProtoMerge() {
  auto merge_map =
      cppgc::MakeGarbageCollected<GCedMap<uint32_t, CXFA_Node>>(
          GetHeap()->GetAllocationHandle());
  auto node_vector =
      cppgc::MakeGarbageCollected<GCedVector<CXFA_Node>>(
          GetHeap()->GetAllocationHandle());

  // Exactly TWO Persistent roots on the stack:
  cppgc::Persistent<GCedMap<uint32_t, CXFA_Node>> persistent_map(merge_map);
  cppgc::Persistent<GCedVector<CXFA_Node>> persistent_vec(node_vector);

  // Use directly via .storage:
  persistent_map->storage[key] = node;
  persistent_vec->storage.push_back(node);
  // Re-entrant JS can trigger GC safely; all nodes are fully reachable.
}
```

> **Speaker Note**: Show how little code changed in the caller while completely
> eliminating the vulnerability.

---

### Slide 12: Marking & Sweeping Configuration

**Tuning Standalone `cppgc::Heap` Options**

```cpp
cppgc::Heap::HeapOptions{
    {},
    // 1. Stack Support: Conservative scanning disabled due to STL
    // incompatibility.
    cppgc::Heap::StackSupport::kNoConservativeStackScan,
    // 2. Marking: Atomic marking eliminates concurrency race conditions.
    cppgc::Heap::MarkingType::kAtomic,
    // 3. Sweeping: Incremental & concurrent sweeping hides deallocation
    // latency.
    cppgc::Heap::SweepingType::kIncrementalAndConcurrent,
    {}}
```

* **Why `kAtomic` Marking?**
  * Concurrent marking requires strict, pervasive write barriers on every
    pointer mutation.
  * In a DOM engine with non-Blink wrappers, missed write barriers during
    concurrent marking cause silent memory corruption.
  * Atomic marking guarantees correctness during complex DOM mutations.
* **Why `kIncrementalAndConcurrent` Sweeping?**
  * Sweeping involves running C++ destructors and freeing pages.
  * Offloading sweeping to background worker threads yields substantial
    main-thread responsiveness gains.

> **Speaker Note**: Contrast atomic marking vs. concurrent marking trade-offs in
> embedders.

---

### Slide 13: Summary & Rules of Thumb for Embedders

**Lessons for Adopting Oilpan in C++ Projects**

1. **Beware the Stack Scanning Illusion**:
   * If a project uses standard library containers (`std::vector`, `std::map`),
     conservative stack scanning cannot be safely enabled.
2. **Explicit Roots for Stack Locals**:
   * Any GC object held only across re-entrant calls must be rooted.
3. **Amortize Root Overhead**:
   * Never create `std::vector<cppgc::Persistent<T>>`.
   * Create `cppgc::Persistent<GCedVector<T>>` instead to collapse $N$ roots
     into 1.
4. **Preserve STL Ergonomics**:
   * Use lightweight GC wrappers with public storage rather than wrapping
     hundreds of STL container methods.
5. **Enforce with Tests**:
   * Force garbage collections (`FXGC_ForceGarbageCollection`) during unit tests
     to verify reachability and catch unrooted locals before production.

---

## Technical Reference & Architecture Deep Dive

### 1. The Anatomy of an Oilpan Crash Under Conservative Scanning

When conservative stack scanning is enabled
(`cppgc::Heap::StackSupport::kConservativeStackScan`), the collector traverses
word-aligned memory on the thread stack. For each word, it queries the
`PageBackend` to determine whether the address points within an allocated normal
or large page managed by `cppgc`.

If a pointer matches an allocated object, `cppgc` locates the
`HeapObjectHeader`:

```cpp
HeapObjectHeader* header =
    BasePage::FromPayload(ptr)->ObjectHeaderFromInnerAddress(ptr);
```

The header maintains several bitfields:
* `kMarkBitMask`: Indicates mark status during the GC cycle.
* `kFullyConstructedBitMask`: Indicates whether the constructor has completed.

```cpp
bool HeapObjectHeader::IsInConstruction() const {
  return !Decode<FullyConstructedField>(encoded_high_);
}
```

When an object is allocated via `MakeGarbageCollected<T>()`:
1. Storage is allocated; the header is initialized with
   `IsInConstruction = true`.
2. The placement `new` invokes `T::T(...)`.
3. If an allocation inside `T::T(...)` triggers garbage collection, the
   collector finds `header`.
4. If the collector invoked
   `header->GetGCInfo().trace(header->ObjectStart(), visitor)`, it would
   dispatch to `T::Trace()`. However, `T`'s virtual function table may not yet
   be established (if in a base constructor), and its members are partially
   uninitialized.
5. `cppgc` avoids calling `Trace()` by checking `IsInConstruction()`, falling
   back to `TraceConservatively()` which scans the bytes from `ObjectStart()` to
   `ObjectEnd()`.

#### Where the Model Breaks Down
In Blink, all containers are `HeapVector`, whose backing store is itself a
`cppgc`-allocated array (`HeapArray`) with its own `HeapObjectHeader` inside the
GC cage.

In standard C++, `std::vector` allocates using `std::allocator`, which calls
`malloc()`. The resulting buffer:
* Has no `HeapObjectHeader`.
* Resides outside the `cppgc` memory cages (`CagedHeap`).
* Is ignored by `TraceConservatively()`.

Consequently, pointers stored inside standard library containers within an
in-construction object are missed, leading to premature reclamation of reachable
objects.

---

### 2. Root Set Overhead Comparison

The following table compares memory and CPU overhead when tracking 1,000
stack-local nodes across a re-entrant JavaScript call:

| Metric | Raw Pointers | Vector of Persistents | Persistent GCedVector |
| :--- | :--- | :--- | :--- |
| **Type** | `vector<T*>` | `vector<Persistent<T>>` | `Persistent<GCedVec>` |
| **GC Safety** | **Unsafe** (UAF) | **Safe** | **Safe** |
| **Global Roots** | 0 | 1,000 | **1** |
| **Registration** | None | 1,000 insertions / locks | **1 insertion** |
| **Destruction** | None | 1,000 removals | **1 removal** |
| **Root Scan** | 0 ms | High ($O(N)$ root walk) | **Negligible ($O(1)$)** |
| **Ergonomics** | Native STL | Clunky iterators | **Direct `.storage`** |
