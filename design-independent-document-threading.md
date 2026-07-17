# Design: Independent Document Threading in PDFium

| | |
|---|---|
| **Status** | Proposal / Draft (for pdfium@ discussion) |
| **Author** | rulongchen@chromium.org |
| **Visibility** | Public |
| **Implementation status** | Reference prototype; the proposed upstream work is split into independently reviewable CLs (§10) |

> This document proposes a **first scoped** thread-safety milestone
> for PDFium. It is intended for a public tracking issue and pdfium@ discussion
> before implementation CL review, per [CONTRIBUTING.md](CONTRIBUTING.md)
> (§Communication, §Public APIs). The public contract is proposed to ship marked
> `// Experimental API.`

---

## 1. Summary (TL;DR)

Today "None of the PDFium APIs are thread-safe" (public/fpdfview.h). Embedders that
want to render many documents in parallel must run multiple processes.

This proposal adds a default-off GN experiment,
`pdf_enable_independent_document_threads`, under which **independent
`FPDF_DOCUMENT` handles are usable concurrently from different threads**. A strict
thread-affinity rule pins a document and *every* handle derived from it to the
thread that created the document. It does **not** promise concurrent access to the
same document, cross-thread handoff, or parallel JavaScript/XFA execution. Builds
without the flag retain the existing single-threaded public contract and plain hot
path reference counts.

It achieves this by hardening shared mutable state and the lifetimes of objects
shared across documents (reference counts, font/CMap caches, FreeType, LCMS, and
V8/XFA runtime globals) while leaving the large body of per-document state
untouched — it is already single-owner. The headline performance choice is
**per-thread FreeType libraries**, so text rendering of independent documents runs
without a global lock.

**Milestone-1 scope (explicit decision).** The proposed safety contract covers both
NoV8/NoXFA and V8/XFA source builds. Parsing, querying, and rendering independent
documents may still run in parallel in a V8/XFA build, but JavaScript and XFA runtime
execution is serialized. NoV8/NoXFA is the first performance configuration because
it isolates the native document pipeline; V8/XFA remains part of the correctness
matrix before the Experimental contract is enabled in any supported build (§9–§11).

---

## 2. Background & Motivation

- **Current state.** PDFium is single-threaded by contract. Embedders serialize all
  calls behind their own mutex, or shard work across processes.
- **The process-based answer and its limits.** Multi-process rendering works and is
  what the corpus tooling does, but it imposes IPC, memory duplication of the whole
  library image, and lifecycle-management cost on embedders whose natural unit of
  parallelism is "one document per worker thread" (server-side conversion, thumbnail
  fan-out, batch rasterization).
- **Observation.** The *overwhelming majority* of mutable state in a render is
  already owned by a single `CPDF_Document` and its derived objects. Only a small,
  enumerable set of caches and library globals is shared across documents. If that
  set is made safe, independent documents on independent threads never touch
  unsynchronized shared mutable state.

This milestone does **not** attempt full thread-safety, same-document concurrency,
or a change to PDFium's process model. It is the smallest useful step.

---

## 3. Goals / Non-Goals

### Goals
1. With `pdf_enable_independent_document_threads=true`, two or more independent
   `FPDF_DOCUMENT`s may be loaded, queried, rendered, and closed concurrently on
   distinct owning threads without data races or corruption.
2. V8/XFA builds obey the same document-affinity contract while serializing only
   JavaScript/XFA runtime work; parallel script execution is not promised.
3. Minimize cost and preserve behavior for existing single-threaded embedders
   (Chromium is the reference consumer). This is a design **target to be validated by
   benchmarks before exposing the public contract**, not a measured guarantee (see
   §7, §9, and §11).
4. No new public API surface beyond a documented, *experimental* contract.

### Non-Goals
1. Concurrent access to a **single** `FPDF_DOCUMENT` or any handle derived from it.
2. **Handoff** of a document (or derived handle) from one thread to another, even
   serialized.
3. Parallel **JavaScript or XFA** execution.
4. A runtime enforcement mechanism for the contract (see §7).
5. Automatic worker scheduling or migration of document ownership.

---

## 4. Contract Summary

When `PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS` is defined, the blanket "nothing is
thread-safe" note is replaced with an Experimental contract. This section summarizes
the contract; `public/fpdfview.h` and each callback API are authoritative:

- `FPDF_InitLibrary*()` / `FPDF_DestroyLibrary()` are process-wide lifecycle APIs.
  Call neither concurrently with a PDFium API or callback. Before destroying the
  library, close all handles and complete callback-specific teardown.
- Embedders **may** use independent `FPDF_DOCUMENT` handles concurrently from
  different threads.
- A single `FPDF_DOCUMENT` and **all** handles derived from it (`FPDF_PAGE`,
  `FPDF_FORMHANDLE`, text/search/annotation/progressive-render handles, …) are
  **thread-affine**: use and close them on the thread that loaded/created the
  document. This includes different `FPDF_PAGE`s of the same document. Serialized
  handoff to another thread is **not** supported. Concurrent reentry is **not**
  permitted.
- Auxiliary handles used by a document operation are thread-affine to that document;
  objects attached to a document inherit the document's affinity.
- Process-wide configuration and callback APIs must be set **before** concurrent
  document use; embedder callback state must remain valid for all in-flight calls.
  Document-local callbacks from independent documents may run concurrently, so any
  embedder state shared by those callbacks must be synchronized unless that callback
  family explicitly promises serialization.
- `PDF_ENABLE_V8` / `PDF_ENABLE_XFA` builds serialize JavaScript and XFA runtime
  execution internally. This preserves the cross-document safety contract but does
  **not** provide parallel JavaScript/XFA execution.
- Unsupported-feature and `SystemFontInfo` callbacks are mutually serialized and
  same-thread recursive. V8/XFA reentry is limited to the same active PDFium
  V8/runtime scope. A callback that began outside such a scope may not enter V8/XFA,
  even if the embedder already holds the target isolate's Locker.

The enabled contract is marked exactly `// Experimental API.` in
`public/fpdfview.h`. Without the build flag, the original single-thread-only note
remains in force.

| API / handle family | Ownership and concurrency rule |
|---|---|
| `FPDF_InitLibrary*`, `FPDF_DestroyLibrary` | Process-wide quiet-point lifecycle; never concurrent with PDFium calls or callbacks. Destroy only after closing every handle and completing callback teardown. |
| Process configuration and callback registration | Process-wide; complete before concurrent document work. |
| `FPDF_DOCUMENT` | One owning thread for its full lifetime; independent documents may have different owners. |
| Pages, form handles, text/search, annotations, progressive render and all other document-derived handles | Same owner thread as the source document; no handoff or concurrent reentry. |
| Embedder timer callbacks | With the experiment enabled, invoke on the registering thread; a callback on another thread is dropped. After `FFI_KillTimer`, discard queued callbacks before reusing the raw id as documented by `public/fpdf_formfill.h`. |

### 4.1 Build and compatibility model

Milestone 1 is a **source-build capability**, not a runtime-negotiated feature.
`pdf_enable_independent_document_threads` controls both the implementation and the
`PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS` documentation visible to the embedder.
The C ABI, public structure layouts, and function signatures do not change.
The unconditional `FPDF_DestroyLibrary()` wording is tightened to require closing
live objects first; this documents the lifetime precondition on which existing
teardown already depends and should land as a separate documentation CL.

As with other PDFium build features, an embedder must compile against the public
headers and public compile definitions produced by the same PDFium build. Defining
the macro against a flag-disabled binary, or omitting it while using a flag-enabled
binary, is an unsupported configuration. A distributor of prebuilt PDFium binaries
must ship matching headers/definitions and publish whether the experiment is
enabled. There is no runtime capability query in this milestone; adding one would be
a separate public-API proposal if prebuilt-binary consumers require it.

---

## 5. Threading Model

State reachable from a document's load/query/render/close path is partitioned into
three classes. The invariant: **for two documents on two threads, every object they
both reach is in class A or C; everything mutable-and-shared is in class C.**

- **A — Immutable after init (shared, lock-free).** Built during serialized
  `FPDF_InitLibrary`, read-only thereafter: stock color spaces, content-stream
  opcode tables, standard encoding tables. No synchronization needed.
- **B — Document-sequence-owned (isolated).** At most one thread touches it because
  the owning document is thread-affine: the parser, page tree, per-document caches
  (ICC/transfer-function/pattern/Type3, JBIG2 context), stock-font arrays,
  thread-local render/parser recursion budgets, AcroForm AP-generation policy. No
  synchronization needed; several items were **de-globalized** to make this true
  (see §6.6).
- **C — Shared global, internally synchronized.** Genuinely reused across documents:
  predefined CMap cache, font byte-stream cache, LCMS, and the V8/XFA runtime globals.
  Each is made atomic or locked. In experiment-enabled builds, mutable FreeType faces
  and the glyph caches that drive them are instead isolated per thread.

The design is a deliberate **hybrid**: isolate what is cheap and document-specific,
share-and-synchronize what is expensive and genuinely reused, keep immutable data
shared and lock-free.

The following inventory is the review checklist for shared mutable state. A new
cross-document path must be added here, assigned an owner/synchronization strategy,
and covered by the validation matrix before the contract can be enabled.

| State or subsystem | Ownership before the experiment | Enabled-build strategy | Primary validation |
|---|---|---|---|
| `Retainable` and string-data reference counts | Objects may be retained by multiple document caches | Atomic retain/release and CoW uniqueness checks | Concurrent retain/release and string-copy tests under TSan |
| FreeType libraries, faces, glyph caches | Process-wide library and reusable faces | Per-thread library and face cache; faces never cross threads | Cross-document font identity, rendering, and lifetime tests |
| Font bytes and predefined CMaps | Process-wide reusable caches | Immutable retained bytes plus bounded, mutex-protected publication | Concurrent lookup, eviction, replacement, and stale-generation tests |
| CFGAS installed-font metadata | Process-global manager with cached live faces | Immutable descriptor generations; selected faces are created per thread | Concurrent XFA lookup and provider-refresh tests |
| LCMS default-context objects | Process-global library context | Serialize profile/transform lifetime; keep per-document transforms independent | Concurrent create/transform/destroy tests |
| PWL and JavaScript timers | Process-wide raw-id registries | Per-thread registries with JS generation checks and explicit teardown | Id reuse, callback affinity, shutdown, and form teardown tests |
| Parser/render recursion budgets | Process-global counters | Thread-local, RAII-restored budgets | Cross-parser and nested-render recursion tests |
| V8/XFA runtime globals | Process-global runtime/isolate state | Ordered isolate/runtime locks around script/runtime scopes | Reentry, multi-isolate, XFA-load, and teardown tests |
| Legacy embedder callbacks | Independent unsynchronized callback families | One ordered, same-thread-recursive callback gate | Cross-family serialization and reentry tests |
| Process configuration and error state | Mutable ambient globals | Configure at a quiet point; atomic, gated, or thread-local reads | Configuration-race and per-thread last-error tests |

---

## 6. Design Details

### 6.1 Reference counting (`core/fxcrt`)
- With `pdf_enable_independent_document_threads=true`, `Retainable` and
  `StringDataTemplate` (ByteString/WideString copy-on-write) reference counts use
  `std::atomic`. Increment is relaxed; decrement is acq_rel with deletion on the
  final decrement; the CoW uniqueness check uses an acquire load. With the flag
  disabled, those fields and operations remain plain integers, so existing
  single-threaded consumers do not pay an unmeasured atomic-RMW cost.
- **Why atomic and not isolation:** class-C objects are *genuinely* shared across
  document threads by reference — for example, a predefined `CPDF_CMap` or immutable
  `FontCacheEntry` byte stream handed to two documents. Their refcounts are therefore
  touched concurrently and must be atomic. `CFX_GlyphCache` is keyed by a per-thread
  face and is not itself a cross-thread object.
- `WeakPtr` and `ObservedPtr` stay non-atomic and document-sequence-owned; the
  contract does not permit sharing them across document threads. `Observable`
  notification uses a reentry-safe pop/notify loop, but adds no per-object mutex.
- The correctness experiment does not change the PDFium-owned general and string
  PartitionAlloc roots or claim process-global thread-cache indices. Allocator-root
  thread caches are a separate process policy and performance experiment, not a
  prerequisite for the independent-document contract.
- The standalone benchmark exposes the default malloc-root thread cache as an
  explicit `malloc_thread_cache=off|on` measurement dimension. Feature-enabled and
  feature-disabled binaries must use the same setting when measuring the threading
  experiment's cost. PDFium does not configure the process allocator from
  `FPDF_InitLibrary*()` because allocator ownership belongs to the embedder.

### 6.2 Font execution context (`core/fxge`)
- FreeType is not thread-safe at the `FT_Library` level. Rather than serialize every
  glyph operation behind one global lock, experiment-enabled builds lazily create one
  `CFX_ThreadFontContext` per font-active thread. It owns that thread's `FT_Library`
  and a bounded 256-entry strong face cache. Closing one document does **not** trim a
  thread-wide cache that another document on that thread may reuse. TLS destruction
  releases the context when the worker exits; a lifecycle generation also permits an
  explicit reset at a process-wide quiet point.
- Default-off builds preserve the existing externally serialized contract with one
  lazy process-wide font context, not TLS. This avoids releasing plain-refcounted font
  data from an unsynchronized worker-thread TLS destructor. The holder itself is
  intentionally leaked, while library teardown explicitly resets all owned state.
  Document close trims external faces before purging unowned byte entries. Thus
  serialized calls may move between threads without changing the legacy lifetime
  contract.
- Every `CFX_Face` is created against the current font execution context's library,
  stores a `RetainPtr<CFX_FTLibrary>`, and drives *that* library for all FreeType calls
  (glyph load/render, metrics, charmaps, MM/variation). In enabled builds that context
  is thread-local; in default builds the embedder's external serialization protects the
  process-wide context. The global FreeType mutex and its per-operation lock sites are
  removed.
- **Enabled-build correctness rests on:** no `CFX_Face` (nor a `CFX_GlyphCache` that
  drives one) is ever shared across threads. This holds because faces are built per call, the
  font-byte caches store *bytes* not faces, glyph caches are keyed by per-thread
  `CFX_Face` instances, and CFGAS no longer caches live faces (§6.4). Result: independent
  documents rasterize text **in parallel**, no lock.

### 6.3 Font caches (`core/fxge`, `core/fpdfapi/font`)
- `CFX_FontMapper::{face,ttc}_map_` and `CPDF_FontGlobals::cmaps_` are
  process-global, guarded by their owners' mutexes. Glyph caches have no
  process-global registry.
- The font-byte caches are **bounded** at 256 entries. Eviction selects an
  unreferenced entry in map order; it is deliberately not described as LRU. The
  face cache is also bounded at 256 entries and evicts in key order: one cache per
  thread with the experiment enabled, one process-wide cache in default builds.
  The CMap cache is a bounded load-once-forever set of predefined CMaps.
- Replacing or clearing `SystemFontInfo` invalidates every provider-derived font-name
  index and the normal, TTC, and XFA byte caches. Existing callers may retain old
  immutable bytes through their live faces, but every later lookup creates a new
  cache entry from the current provider instead of reusing stale bytes by key.
- Provider replacement or clearing swaps the old implementation under the FontMapper
  mutex, then destroys it after releasing that mutex while still holding the legacy
  callback gate. An embedder `Release` callback may therefore reenter FontMapper
  without self-deadlocking, while callback families remain serialized. A monotonically
  increasing provider generation rejects stale enumeration results and cache
  publication. A font handle remains bound to the same strong provider snapshot for
  mapping, data reads, and deletion even if a provider callback installs a replacement.
- Installed-font enumeration is an explicit publication protocol. `LoadInstalledFonts`
  reports `complete`, `would-block`, or `stale` together with the provider generation
  current when it returns. Only `complete` proves that generation's catalog is final
  and permits consumers to publish descriptors or negative caches; no provider and a
  version-2 provider are valid complete-empty catalogs. `would-block` and `stale` do
  not authorize publication for their returned generation. A provider replacement
  during `EnumFonts` invalidates the partial old epoch; the outer refresh retries and
  enumerates the replacement provider before publishing.
- **Glyph-cache ownership stays rooted in `CFX_Font`.** A cache strongly retains its
  `CFX_Face`; the face keeps only an `ObservedPtr` back to the current cache so fonts
  sharing that face can reuse it without forming a cycle. Releasing the last strong
  cache reference clears the weak slot, and a later request creates a fresh cache.

### 6.4 XFA font manager (`xfa/fgas/font`)
- The process-global `CFGAS_FontMgr` previously cached **live** `CFGAS_GEFont` /
  `CFX_Face` objects (`hash_2fonts_`, `CFGAS_FontDescriptor::face_`), which would be
  shared across XFA documents on different threads — incompatible with per-thread
  FreeType libraries.
- Redesigned to a **factory**: descriptors retain metadata and a FontMapper index,
  while their collection retains the provider generation instead of an entire
  installed-font byte corpus. Enumeration reads each file transiently to extract
  metadata without populating the strong XFA byte cache. A selected candidate loads
  through the generation-checked, bounded
  FontMapper cache, and `CFX_ThreadFontContext` creates or reuses its `CFX_Face` only
  on the calling thread. The CFGAS mutex is released before provider callbacks,
  font-byte reads, face lookup, and Unicode probing. Live `CFGAS_GEFont` objects
  remain per-document/per-app; no face crosses threads.
- Each enumeration publishes one immutable, reference-counted descriptor
  collection. Candidate caches store indices into that collection; a lookup retains
  the collection once before releasing the CFGAS mutex. Refresh can therefore swap
  metadata generations without invalidating the collection object. FontMapper rejects
  a byte lookup whose captured provider generation is stale, rather than applying an
  old descriptor index to a replacement provider.
- First-use enumeration never waits while the current thread owns the legacy
  callback gate: that would block the enumerating thread from entering
  `SystemFontInfo`. With no prior complete snapshot, a reentrant lookup returns no
  result and does not populate a candidate/negative cache from a partial font list.
  If a prior complete snapshot exists, lookups continue using it while refresh is in
  progress. Windows
  lookups snapshot the selected descriptor fields under the CFGAS mutex, release
  it, and only then call `CFGAS_GEFont::LoadFont`.
- Lazy first-use enumeration and explicit provider refresh share one
  claim/enumerate/publish/notify state machine. A `would-block` attempt publishes
  nothing and retains any prior complete snapshot and its caches; without such a
  snapshot the lookup returns no result. A `stale` result retries the current provider
  epoch. Clearing a provider publishes a complete empty generation.
  Transient enumeration bytes are released immediately; selected entries participate
  in the bounded FontMapper cache and default-off document-close reclamation.

### 6.5 LCMS color management (`core/fxcodec/icc`)
- LCMS default-context profile/transform **creation and teardown** are serialized by
  one `LcmsMutex` (`cmsOpenProfileFromMem`, `cmsCreate_sRGBProfile`,
  `cmsGetColorSpace`, `cmsCreateTransform`, `cmsCloseProfile`, `cmsDeleteTransform`).
- `cmsDoTransform` is **not** locked: an `IccTransform` is per-document (owned via
  `CPDF_IccProfile`), so under thread-affinity it is only ever driven by its owning
  thread. Locking it would needlessly serialize all color-managed image scanlines.

### 6.6 Recursion depth and de-globalized configuration
- **Render recursion depth** moves from a process-global counter to a
  `thread_local` counter incremented at the one recursion site
  (`CPDF_RenderStatus::RenderSingleObject`, `AutoRestorer`-balanced). Because it
  lives in thread-shared storage at the recursion point, every nested replay
  (background, shading, backdrop, tiling) inherits the current depth automatically —
  with **no** parent pointer threaded through helper layers. `CPDF_RenderStatus`
  still receives its parent for graphic-state/color inheritance, which is separate
  from depth. This is immune-by-construction to "a new nested path forgot to
  propagate depth."
- **Parser recursion depth** is a `thread_local` budget restored by RAII at
  `CPDF_SyntaxParser::GetObjectBodyInternal`. It is shared by every syntax parser
  nested on the current call stack. This matters because resolving an indirect
  stream `/Length` can synchronously parse another object, including one from an
  object stream that constructs a fresh `CPDF_SyntaxParser`; an instance counter
  would reset at each hop and fail to bound attacker-controlled stack growth. TLS
  preserves the cross-parser limit while independent document threads retain
  independent budgets.
- **AcroForm AP-generation** was a process-global flag (`s_bUpdateAP`); it is now an
  explicit `CPDF_AnnotList(..., bool generate_ap)` parameter.
- **Config/ambient globals** are atomic, gated, or thread-local: sandbox policy,
  print mode, `FX_Random` seed, time/localtime hook pointers, and
  `FPDF_GetLastError` (thread-local, matching Win32 `GetLastError` semantics). The
  unsupported-feature handler is protected by the legacy callback gate (§6.9).
  These still follow the "set before concurrent use" clause.

### 6.7 Timers (`core/fxcrt`, `fxjs`)
- Active timer ids are unconditionally unique within each form-fill interface.
  Default builds keep process-wide timer registries, so ids must additionally be
  process-wide unique for each embedder callback function. Duplicate ids are
  contract violations. PDFium keeps the existing registry entry and kills the
  duplicate registration; a nonconforming handler cannot rely on which native timer
  a raw-id `KillTimer` affects.
- With the experiment enabled, PWL and JS timer registries are `thread_local` maps
  from embedder timer id to the timer registered on that thread. This structurally
  prevents an id reused on a different document thread from dispatching to the wrong
  timer. It also makes callback-thread affinity explicit: invoking the callback on
  another thread finds no registration and is dropped.
- Reusing a still-live id in the applicable registry rejects and kills the duplicate
  without replacing the existing registry entry. JS `GlobalTimer` also assigns a
  monotonic registry generation and revalidates `(id, generation)` after user code returns,
  so destruction/replacement during the callback cannot continue against a new
  timer. The lower-level PWL callback carries only the raw id and therefore has no
  equivalent generation token. Because an embedder callback also carries only the raw
  id, `FFI_KillTimer` requires queued callbacks for the killed registration to be
  suppressed before an id is reused. In enabled builds, destruction removes the
  registration from its thread-local registry even after process timer shutdown. In
  default builds, shutdown may already have deleted the process registry; later timer
  destruction still calls `FFI_KillTimer` while its handler remains valid. Registry
  cleanup alone cannot distinguish a queued raw id across destroy/re-init, so the
  embedder's discard/no-callback obligation remains necessary. Form-fill teardown
  destroys the JS runtime and kills every active production timer before calling
  `FPDF_FORMFILLINFO::Release`.

### 6.8 V8 / XFA runtime serialization (`fxjs`, `xfa`)
- A configured embedder-provided `v8::Isolate` is shared across documents; managed
  runtimes may own separate isolates. V8 forbids concurrent access to one isolate, and
  PDFium serializes the FXJS runtime globally, so cross-document script **must**
  serialize. This lock covers V8/XFA runtime scopes, not an entire document
  operation; native parsing, querying, and rendering outside those scopes can still
  proceed on other document threads.
- A process-global `std::recursive_mutex` (`ScopedFXJSRuntimeLock`) plus a per-isolate
  `v8::Locker` (`ScopedFXJSIsolateLocker`) wrap every FXJS/XFA scope-entry point.
  Construction order is **Locker before runtime mutex**. This is required because
  an embedder may enter PDFium while already holding the isolate Locker; PDFium must
  never hold its runtime mutex while waiting for that Locker.
- V8-touching helpers (`Execute`, bound-object creation, global-object access, and
  `JS_DateParse`) acquire `ScopedFXJSIsolateLocker` themselves rather than relying on
  an undocumented caller-held Locker. In experiment-enabled builds the blocking order
  is **V8 Locker before FXJS runtime mutex before legacy callback gate**. XFA loading
  acquires its V8/runtime scope before it reaches legacy font callbacks; it does not
  hold the callback gate around the whole load.
- A legacy callback that already runs inside the same PDFium V8/runtime scope may
  reenter it recursively. A callback entered outside V8 may not enter V8/XFA in an
  experiment-enabled build, even when the embedder pre-holds the target isolate
  Locker: a different isolate may own the process-wide runtime lock while waiting for
  the callback gate. `FPDF_LoadXFA` rejects the entry before creating a lazy runtime
  or mutating load state. Process lifecycle operations remain quiet-point-only.
  Default-off builds retain their externally serialized, multi-isolate reentry
  behavior because no competing PDFium API can form the cross-thread cycle.
- The embedder must keep an isolate locked for the full lifetime of a PDFium
  V8/runtime scope and every callback entered from that scope. In particular it may
  not use `v8::Unlocker` or transfer the isolate before the scope returns. Otherwise
  Unlocker restoration can wait for the isolate while another thread holds it and
  waits for PDFium's process-wide runtime mutex. V8 does not expose Unlocker
  transitions to PDFium, so this is an explicit experimental-contract requirement.
- Supporting fixes: FXJS global isolate init/teardown and `g_isolate_ref_count` are
  taken under the runtime lock; `FPDF_LoadXFA` runs under it; XFA `ExecutionResult`
  resets its `v8::Global` while holding the isolate lock; `FXGC` heap-lifetime
  accounting is atomic; XFA FormCalc→JS recursion depth is `thread_local`; the FWL
  listener-key counter is atomic; timezone setup uses `std::call_once`.

### 6.9 Legacy embedder callbacks (`core/fxcrt`, `core/fxge`, `fpdfsdk`)
- Unsupported-feature and `SystemFontInfo` callbacks share one process-wide
  recursive `ScopedLegacyEmbedderCallback` gate. Same-thread reentry remains
  supported, while different callback families can no longer hold independent
  locks and form an ABBA cycle. The scope also records gate ownership per thread.

The complete experiment-enabled acquisition order is:

| Order | Synchronization scope | May call/wait on |
|---|---|---|
| 1 | Per-isolate V8 Locker | FXJS runtime scope |
| 2 | Process-wide FXJS runtime mutex | Legacy callback gate |
| 3 | Process-wide legacy callback gate | FontMapper data mutex |
| 4 | FontMapper data mutex | No earlier scope in this table |

FontMapper and CFGAS enumeration condition variables never wait while the current
thread owns the legacy gate, because the enumerating thread may need that gate to
finish. CFGAS never holds its manager mutex while entering `SystemFontInfo`; Windows
lookup paths snapshot descriptor values and release the manager mutex before loading
a font. Callback implementations must still complete registration/configuration
before concurrent use.

- Unsupported-feature and `SystemFontInfo` callbacks remain mutually serialized and
  same-thread recursive. Reentry that would add a callback-gate-to-V8/runtime edge is
  rejected in experiment-enabled builds unless the current thread already owns the
  same PDFium V8/runtime scope. This removes the reachable same- and cross-isolate
  ABBA instead of relying on recursive mutexes or an external Locker to mask it.
- FontMapper presence/configuration reads use only its data mutex; the process-wide
  callback gate is entered only when an actual legacy callback or provider lifetime
  transition can occur. Initial font selection still serializes legacy `MapFont` /
  `GetFontData` callbacks because the legacy interface does not promise thread-safe
  embedder implementations; cached face use and glyph rasterization remain parallel.

---

## 7. Cost to Existing (Single-Threaded) Consumers

Honest accounting for Chromium and other single-threaded embedders. Low single-thread
cost is a **design target to be validated, not yet a measured result** — and the
primary review question. Numbers must precede exposure of the public contract
(§10 step 8). The manual throughput benchmark and its measurement contract are
documented in [docs/threading-perftest.md](docs/threading-perftest.md).

| Change | Cost | Notes |
|---|---|---|
| Atomic `Retainable`/string refcounts | Uncontended atomic RMW on hot refcounts (every `CPDF_Object`, every ByteString copy) | Present only when the default-off experiment is enabled; perf data is required before changing the default. |
| `WeakPtr` / `ObservedPtr` | No added synchronization or size cost | They remain document-sequence-owned. |
| Font execution context | Enabled: one warm `FT_Library` and at most 256 cached faces per font-active thread. Default: one process-wide context. | Enabled contexts retain across document close and reset on lifecycle generation or thread exit. Default close drops reusable external faces and unowned bytes; library teardown resets the intentionally leaked holder. |
| CFGAS descriptor snapshot | One collection-level retain/release per non-Windows XFA font lookup; selected fonts may enter the 256-entry byte cache | Enumeration metadata does not retain every installed font file. Candidate entries remain plain indices tied to a provider generation. |
| Font/CMap/LCMS/timer locks | Uncontended lock acquire on cache/setup paths | Off the per-glyph hot path |
| Legacy callback gate | One uncontended recursive-lock acquire per unsupported-feature or `SystemFontInfo` callback family entry | Closes callback-family races and participates in the V8/runtime lock order. `FPDF_LoadXFA` does not hold it for the full load. Per-glyph FreeType work does not enter the gate, but a new substitution may still call `MapFont` even when font bytes are cached. |
| `thread_local` recursion budgets | One TLS load at each render or syntax-parser recursion entry | Bounds nested work across helper/parser instances without cross-thread sharing. |

There is **no** new Release-build owner bookkeeping. The contract is validated by
TSan-backed tests and stated in documentation; it is not runtime-enforced. TSan
detects races in the *covered test executions*; it does not enforce embedder behavior
or catch same-document misuse outside those tests. The unflagged font implementation
does change cache mechanics; default-off document close explicitly reclaims external
faces and unowned byte entries to preserve the prior lifetime profile.

---

## 8. Alternatives Considered

- **Multiple processes (status quo).** Works; rejected as the *only* option because
  it forces IPC and full-image memory duplication on embedders whose parallelism unit
  is a thread-per-document.
- **One global lock around all of PDFium.** Trivially correct, zero parallelism —
  identical to what embedders already do behind their own mutex. No benefit.
- **Global FreeType lock (earlier iteration).** Correct but serializes *all* glyph
  rasterization process-wide, defeating the parallel-render goal. Replaced by
  per-thread `FT_Library` (§6.2).
- **Full per-document isolation (no shared caches).** Simplest and lock-free, but
  duplicates large font/CMap data per document/thread. Rejected for memory; the
  hybrid keeps expensive immutable data shared.
- **`RefCounted` vs `RefCountedThreadSafe` type split.** A per-type split may reduce
  the enabled experiment's cost further, but is a larger ownership refactor. The
  current build-flag split already preserves the zero-atomic default while evidence
  is gathered.
- **Runtime Debug guard registry (earlier iteration).** A per-handle owner registry
  that aborted on contract violations. Removed because hand-written,
  scanner-policed bookkeeping was disproportionate to a Debug-only detector. TSan on
  the concurrency tests provides dynamic detection at far lower maintenance cost.

---

## 9. Testing & Validation

The design is accepted only after the supported matrix below passes. Exact test
counts and one-off command logs belong in the tracking issue and CL descriptions;
they are deliberately not copied into this document because they become stale as
the tree changes.

| Dimension | Required coverage before enabling the public contract |
|---|---|
| Experiment | Flag off and flag on |
| JavaScript/forms | NoV8/NoXFA and V8/XFA; V8-without-XFA where it exercises a distinct build path |
| Build mode | Debug and optimized Release |
| Renderer/font backend | AGG and supported Skia/Fontations combinations exercised by CQ |
| Allocator | Supported PartitionAlloc configurations; performance comparisons use the same malloc-thread-cache policy |
| Dynamic race evidence | Dedicated Linux TSan outputs for flag-off and flag-on supported paths |
| Platforms | Linux plus Win, Mac, and Android CQ for every affected supported configuration |
| Static graph | Full `gn check` after each GN configuration is generated |
| Regression suites | Full unit and embedder suites, not only newly added filters |

The concurrency suite covers both successful operations and lifetime edges:

- independent document load/query/render/close and output determinism;
- flag-on per-thread and default process-wide FreeType identity;
- glyph-cache and font-byte lifetime, bounded eviction, and provider replacement;
- transient CFGAS enumeration, immutable descriptor publication, and stale epochs;
- concurrent LCMS create/transform/destroy;
- callback serialization, recursive reentry, and non-waiting enumeration paths;
- timer id reuse, thread affinity, generation checks, shutdown, and form teardown;
- render and cross-parser recursion bounds; and
- V8/XFA scope entry, multi-isolate ordering, rejection paths, and teardown.

TSan runs use a dedicated generated output whose GN args simultaneously include
`is_tsan=true` and the intended experiment/V8/XFA values. Flag-only concurrency
tests must appear in `--gtest_list_tests` before the run is accepted. Tests that
intentionally construct a prohibited lock-order edge, such as releasing an isolate
with `v8::Unlocker` inside a PDFium runtime scope, run only as negative Debug tests;
they are excluded from TSan because the expected inversion is itself a sanitizer
failure.

The rollout gates are:

1. Zero failures in the static, unit, embedder, CQ, and supported-path TSan matrix.
2. Flag-off SafetyNet/corpus results remain within the project's accepted noise and
   regression policy; any statistically significant change is investigated.
3. Flag-on single-thread instruction count, wall time, and peak RSS are reported for
   representative text, image, and form documents before any default change.
4. Multi-thread results demonstrate useful scaling for both warm-document rendering
   and load/render/close, with allocator policy held constant. Per-thread FreeType
   and cache memory growth is measured alongside throughput.
5. The tracking issue records the exact revision, toolchain, GN args, inputs,
   commands, raw results, and OWNERS' gate decision.

---

## 10. Rollout Plan

1. **Public tracking issue + pdfium@ discussion + this doc** — get embedders' and
   OWNERS' decision on the contract, source-build capability model, and validation
   gates before implementation review.
2. Land the **uncontroversial de-globalizations** first as standalone code-health
   CLs (AP-flag parameterization, timer keys, thread_local
   render depth) — each justified independent of threading.
3. Land build plumbing, tests, and **atomic refcounts behind an internal,
   default-off implementation flag**. Do not expose the public compile definition or
   contract while only part of the implementation is present.
4. Land the **font/FreeType** strategy and CFGAS byte/face split, including the
   corrected bounded cache and document-close policy.
5. Land **LCMS** and the unified legacy callback gate as separate CLs.
6. Land **V8/XFA serialization** separately.
7. Run and publish the complete §9 correctness, performance, and memory matrix.
8. Expose `pdf_enable_independent_document_threads`, its matching public compile
   definition, and the public contract as **Experimental** only after all gates pass.
   Graduate to stable only in a later, separately reviewed decision.

The reference implementation is a single squashed commit for review context; it is
**not** proposed to land as one CL.

The default-off flag is the initial rollback mechanism. If an enabled configuration
finds a correctness or performance regression, disable that configuration before
changing the contract or attempting a forward fix. Because the milestone does not
change the C ABI, disabling it requires no handle or data migration. Remove the flag
only after the stable-contract review establishes that the rollback window is no
longer needed.

---

## 11. Limits, Risks, Open Questions

- **Not runtime-enforced.** A contract violation (same-doc concurrency, cross-thread
  handoff) is undefined behavior. TSan-backed tests validate the *supported* patterns;
  they do not detect misuse in embedder code outside the test suite, and there is no
  runtime guard. This is an explicit trade for minimal Release cost and maintenance.
- **Platform matrix.** Dynamic race evidence begins with Linux/TSan. PDFium's Win,
  Mac, and Android CQ must cover the supported build combinations before the
  Experimental contract is enabled. The rollout issue records the selected builders
  and preserves their results.
- **Windows-only paths.** The GDI/EMF no-bits background-replay recursion paths
  (shading/tiling) are exercised for depth correctness by design but not by a
  running test on Linux; they need a Windows no-bits regression test.
- **Single-thread perf.** Atomic refcounts on the parser's hottest types still need
  corpus and Chromium performance numbers. Until those exist the GN experiment
  remains default-off, so ordinary builds retain plain refcounts and the original
  single-threaded contract.
- **Per-thread FT memory.** Peak usage still includes one `FT_Library` per
  concurrently font-active thread. A long-lived idle worker can retain its library
  until its next generation check or thread exit. Enabled builds intentionally do not
  trim when any one document closes because that thread may host other active
  documents; the cache is bounded at 256 entries per thread. Default-off builds
  reclaim reusable external faces and unowned byte entries at document close.
- **Legacy callback to V8 reentry.** In experiment-enabled V8/XFA builds, a legacy
  callback may reenter only an already-active same-isolate PDFium V8/runtime scope.
  A callback entered outside such a scope cannot enter V8/XFA, regardless of an
  embedder-held Locker; `FPDF_LoadXFA` fails closed. The embedder must not release
  that isolate with `v8::Unlocker`, or transfer it, until the PDFium scope and its
  callbacks return. Default builds preserve the existing externally serialized
  reentry behavior.
- **V8/XFA scaling limit.** JavaScript and XFA runtime scopes serialize, so workloads
  dominated by script execution will not scale with document threads. Native parse,
  query, and render work outside those scopes remains eligible for parallelism.

---

## 12. References

- [public/fpdfview.h](public/fpdfview.h) — proposed contract wording (§4).
- [CONTRIBUTING.md](CONTRIBUTING.md) — §Communication, §Public APIs, §Experimental.
- [public/fpdf_formfill.h](public/fpdf_formfill.h) and
  [public/fpdf_sysfontinfo.h](public/fpdf_sysfontinfo.h) — callback lifetime,
  serialization, and reentry clauses.
- [docs/threading-perftest.md](docs/threading-perftest.md) — reproducible benchmark
  and allocator-comparison procedure.
- `PRESUBMIT.py`'s `-runtime/threadsafe_fn` cpplint exclusion — the in-tree statement
  of the current single-threaded position this proposal asks to revisit.
