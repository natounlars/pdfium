# Independent-Document Threading Benchmark

`pdfium_threading_perftest` measures throughput when independent PDF documents
are processed by multiple threads in one PDFium library instance. It is a manual
benchmark, not a timing assertion in the test suite.

## Build

Use optimized flag-on and flag-off builds with otherwise identical arguments. The
first comparison isolates the native NoV8/NoXFA document pipeline:

```bash
gn gen out/ThreadingPerf --args='is_debug=false pdf_enable_v8=false pdf_enable_xfa=false pdf_enable_independent_document_threads=true'
autoninja -C out/ThreadingPerf pdfium_threading_perftest

gn gen out/ThreadingPerfOff --args='is_debug=false pdf_enable_v8=false pdf_enable_xfa=false pdf_enable_independent_document_threads=false'
autoninja -C out/ThreadingPerfOff pdfium_threading_perftest
```

The target also builds when the experiment is disabled, but that configuration
accepts only `--threads=1`. It provides a baseline for measuring the experiment's
single-thread cost. Measure V8/XFA builds separately with both outputs configured
identically; JavaScript/XFA runtime execution is serialized even though native
document work outside those scopes may still run in parallel.

Record the revision, compiler/toolchain, complete resolved GN arguments, renderer,
font backend, and allocator configuration with every result. Do not compare outputs
that differ in any of those dimensions except the experiment flag being measured.

## Run

Run one worker count directly:

```bash
out/ThreadingPerf/pdfium_threading_perftest \
  --scenario=reuse_document \
  --workload=fill_and_render \
  --malloc-thread-cache=off \
  --threads=4 \
  --iterations=50 \
  --warmup=5 \
  --trials=7 \
  testing/resources/bigtable_mini.pdf
```

Or run isolated processes for several worker counts and calculate scaling:

```bash
testing/tools/run_threading_perftest.py \
  --build-dir=out/ThreadingPerf \
  --threads=1,2,4,8 \
  --scenario=reuse_document \
  --workload=fill_and_render \
  --malloc-thread-cache=off \
  --iterations=50 \
  --warmup=5 \
  --trials=7 \
  testing/resources/bigtable_mini.pdf
```

The runner uses a separate process for each worker count so process-local PDFium
caches from the one-thread run do not prewarm later runs. The OS file and font
caches can still be warm. Alternate run order or repeat the complete comparison
when that distinction matters.

## Allocator Policy

`--malloc-thread-cache=off|on` controls the PartitionAlloc default malloc-root
thread cache for the benchmark process. It defaults to `off`. `on` fails with a
diagnostic when the build does not support that cache. The selected value is
reported as `malloc_thread_cache` in the JSON result.

Treat allocator policy and independent-document threading as separate dimensions.
In particular, compare feature-enabled and feature-disabled binaries with the same
`--malloc-thread-cache` value:

```bash
testing/tools/run_threading_perftest.py \
  --build-dir=out/ThreadingPerfOff \
  --threads=1 \
  --malloc-thread-cache=off \
  testing/resources/bigtable_mini.pdf

testing/tools/run_threading_perftest.py \
  --build-dir=out/ThreadingPerf \
  --threads=1 \
  --malloc-thread-cache=off \
  testing/resources/bigtable_mini.pdf
```

Repeat both commands with `--malloc-thread-cache=on` to measure allocator policy
separately. Enabling it in this executable does not imply that `FPDF_InitLibrary*()`
or production PDFium configures the embedder's process allocator.

## Reproducibility

- Use the same machine, input files, build revision, toolchain, and resolved GN args
  for every flag-on/off comparison.
- Avoid oversubscribing physical cores. Record the CPU model, logical/physical core
  count, operating system, and power/governor settings when they can affect results.
- Run enough trials for stable medians and alternate flag-on/flag-off order. Repeat
  the complete comparison if OS file/font cache warmth or background load changes.
- Include representative text-heavy, image-heavy, and form documents. One PDF or one
  worker count is smoke evidence, not a performance conclusion.
- Keep `--malloc-thread-cache` fixed when measuring the threading feature; vary it
  only as a separate experiment.

## Scenarios

- `reuse_document` creates one document, page, and bitmap per worker before the
  timed interval. Each operation clears and renders the existing bitmap. Document
  setup and teardown are excluded.
- `load_render_close` loads the shared immutable PDF bytes into a new document,
  loads and renders the selected page, and closes all handles on every operation.
  This is a cold-document workload, not a cold-process workload.

`reuse_document` supports three workloads for attributing scaling limits:

- `fill_only` clears the existing bitmap without rendering the page.
- `render_only` initializes the bitmap to white before warm-up, then renders
  without clearing inside each measured operation.
- `fill_and_render` clears and renders on every operation. This is the default
  and preserves the original benchmark behavior.

`load_render_close` supports only `fill_and_render`; otherwise document setup
would remain in the measured operation and obscure the intended attribution.

The input bytes are the only data shared by workers. Every PDFium document, page,
and bitmap handle is created, used, and destroyed by its owning worker thread.
Library initialization and destruction remain on the main thread.

## Metrics

`iterations` is the number of timed operations performed by each worker. Therefore:

```text
operations_per_trial = threads * iterations_per_thread
operations_per_second = operations_per_trial / median_wall_time_seconds
speedup = throughput_N / throughput_1
parallel_efficiency = speedup / N
```

Workers complete setup and warm-up before a main-thread start gate is released.
The main thread stops the wall clock when every worker finishes its timed loop.
Thread creation, warm-up, final bitmap hashing, and `reuse_document` teardown are
outside the measured interval. For `load_render_close`, each worker performs one
additional untimed load/render/close operation to obtain the validation bitmap. A
full bitmap checksum is generated after each trial. Inconsistent checksums across
workers, trials, or runner thread counts fail the run.

Choose enough iterations for the median trial to last at least several hundred
milliseconds. Shorter trials are useful as smoke tests, but scheduler and latch
overhead can dominate their scaling result.

The executable writes one JSON document to stdout and diagnostics to stderr. The
result identifies the renderer, font backend, experiment flag, and whether the
binary is a Debug build. For peak resident memory, measure each worker count
separately, for example:

```bash
/usr/bin/time -v out/ThreadingPerf/pdfium_threading_perftest \
  --threads=8 testing/resources/font_matrix.pdf
```

Use SafetyNet separately to compare single-thread instruction counts across
revisions; see [SafetyNet](safetynet.md).

For an upstream gate report, include flag-off and flag-on single-thread instruction
count, wall time, and peak RSS, followed by 1/2/4/8-thread throughput, speedup,
parallel efficiency, and peak RSS for both benchmark scenarios. Attach raw JSON and
commands to the tracking issue rather than copying transient measurements into the
design document.
