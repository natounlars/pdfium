# Proposal: Standardizing PDFium Test Image Expectation Suffixes and Fuzziness

## 1. Introduction & Motivation

PDFium's test harnesses (`run_pixel_tests.py`, `run_corpus_tests.py`, and
`pdfium_embeddertests`) verify rendering accuracy by comparing pixel output
against reference PNG files. Over time, ad-hoc suffixes have proliferated
across renderers and operating systems, creating naming inconsistencies,
inverted syntax, and complex fallback hierarchies.

The primary inconsistencies to resolve:
1. **GDI Inversion**: GDI is treated partly as a renderer
   (`--use-renderer=gdi`), partly as an OS (`win`), and partly as a hybrid
   prefix (`_gdi_skia` vs. `_skia_win`).
2. **GDI Delegation**: GDI cannot natively render advanced PDF constructs
   (such as alpha blending, soft masks, and smooth shading) and delegates
   fallback rasterization to the compiled-in engine (`AGG` or `Skia`).
3. **Preventing Suffix Explosion for Decoders**: Alternative image decoders
   (such as Skia/Rust JPEG, PNG, and BMP decoders) produce minor mathematical
   variations from legacy decoders (`libjpeg-turbo`, `libpng`). Creating
   decoder-specific suffixes (e.g. `_skia_rust_win.png`) would create an
   unmaintainable Cartesian explosion.

By formalizing **GDI as a 4th platform target** (alongside `linux`, `mac`,
and `win`) and defining **standardized mathematical fuzzy matching for
decoders**, the entire expectation matrix collapses into an orthogonal
 	imes 2$ grid with zero decoder suffixes:

1595189\text{Canonical Suffix} = \text{Renderer} \times \text{Platform}1595189

1595189\{\text{agg}, \text{skia}\} \times \{\text{linux}, \text{mac}, \text{win}, \text{gdi}\} \implies 8\text{ Canonical Suffixes}1595189

---

## 2. The 8 Canonical Suffixes

Every reference image expectation in PDFium strictly maps to one of
**8 canonical suffixes**:

| Platform | Legacy Engine (`AGG`) | Modern Engine (`Skia`) | Description |
| :--- | :--- | :--- | :--- |
| **`linux`** | `""` *(empty baseline)* | **`_skia`** *(or `_skia_linux`)* | Default Linux rendering (FreeType) |
| **`mac`** | **`_mac`** | **`_skia_mac`** | macOS text & font rendering (CoreText/FreeType) |
| **`win`** | **`_win`** | **`_skia_win`** | Windows DirectWrite / GDI font rendering |
| **`gdi`** | **`_gdi`** | **`_skia_gdi`** | Windows GDI display surface emulation |

### Canonical Suffix Search Order
When evaluating a test for a given `(Renderer, Platform)`, the test harness
searches candidate files in a single, universal fallback order:

1. **`_{renderer}_{platform}`** *(most specific: `_skia_gdi`, `_skia_win`,
   `_skia_mac`, `_skia_linux`)*
2. **`_{renderer}`** *(renderer generic: `_skia`)*
3. **`_{platform}`** *(platform generic: `_gdi`, `_win`, `_mac`)*
4. **`""`** *(unadorned baseline, e.g. `foo_expected.pdf.0.png` or `foo.png`)*

---

## 3. Policy on Decoders: Zero Suffixes, Pure Fuzzy Matching

**No image decoder of any kind (Rust JPEG, Rust PNG, Rust BMP, or future codecs)
will introduce a new filename suffix.**

### Mathematical Basis for Decoder Fuzziness
Under international image compression and transform standards:
1. **IEEE 1180-1990 / ISO/IEC 10918-2 (JPEG Compliance)** mandates that planar
   Inverse Discrete Cosine Transform (IDCT) sample error must satisfy
   $\text{Peak Error} \le 1$ and $\text{Mean Squared Error} < 0.02$.
2. **Chroma Scaling in Color Conversion**: Converting planar , Cb, Cr$ samples
   to , G, B$ via standard JFIF / ITU-T T.871 matrices ( = Y + 1.402Cr$,
    = Y + 1.772Cb$) expands the allowable single-sample variation to
   $\Delta \le 3$ in 8-bit integer RGB space.

### The Dual-Constraint Fuzzy Matching Standard
When non-standard decoders (e.g. `PDF_ENABLE_RUST_JPEG`, `PDF_ENABLE_RUST_PNG`,
`PDF_ENABLE_RUST_BMP`) are compiled or active, fuzzy comparison is applied
with two simultaneous constraints:

1595189\text{Pass if: } \quad (\text{Max Channel Delta} \le 3) \quad \text{AND} \quad (\text{Image Mean Squared Error} \le 0.05)1595189

* **Why this is safe for text and line drawings**: Font rendering, line
  strokes, and vector art have exact matches or $\Delta \le 1$ on
  anti-aliasing edges with near-zero MSE ($\ll 0.001$). Any glyph shift or font
  corruption produces large deltas ($\Delta > 100$) and high MSE,
  immediately failing the test.
* **Why this satisfies decoder variations**: Compliant fixed-point and
  floating-point IDCT engines in `libjpeg-turbo` and `Skia/Rust` differ by
  at most 2–3 LSBs across photographic blocks with low MSE ($\le 0.02$),
  passing cleanly without creating duplicate baseline files.

---

## 4. Files to Rename and Consolidate

### A. Rename `_gdi_skia` $\to$ `_skia_gdi` (14 files)
Replaces inverted naming with canonical `_{renderer}_{platform}` syntax:

#### `testing/corpus/` (Corpus Submodule Repo)
* `testing/corpus/pdfium/bug_668762_expected_gdi_skia.pdf.0.png` $\to$
  `bug_668762_expected_skia_gdi.pdf.0.png`
* `testing/corpus/fx/path/transparent_expected_gdi_skia.pdf.0.png` $\to$
  `transparent_expected_skia_gdi.pdf.0.png`
* `testing/corpus/fx/path/11_expected_gdi_skia.pdf.0.png` $\to$
  `11_expected_skia_gdi.pdf.0.png`
* `testing/corpus/fx/image/3_image_imagemask_expected_gdi_skia.pdf.0.png` $\to$
  `3_image_imagemask_expected_skia_gdi.pdf.0.png`

#### `testing/resources/pixel/` (Main Repository)
* `single_point_paths_expected_gdi_skia.pdf.0.png` $\to$
  `single_point_paths_expected_skia_gdi.pdf.0.png`
* `bug_1966_expected_gdi_skia.pdf.0.png` $\to$
  `bug_1966_expected_skia_gdi.pdf.0.png`
* `transfer_function_expected_gdi_skia.pdf.0.png` $\to$
  `transfer_function_expected_skia_gdi.pdf.0.png`
* `transfer_function_expected_gdi_skia.pdf.1.png` $\to$
  `transfer_function_expected_skia_gdi.pdf.1.png`
* `bug_346598551_expected_gdi_skia.pdf.0.png` $\to$
  `bug_346598551_expected_skia_gdi.pdf.0.png`
* `same_color_knockout_fill_expected_gdi_skia.pdf.0.png` $\to$
  `same_color_knockout_fill_expected_skia_gdi.pdf.0.png`
* `bug_440028542_expected_gdi_skia.pdf.0.png` $\to$
  `bug_440028542_expected_skia_gdi.pdf.0.png`
* `bug_2106_expected_gdi_skia.pdf.0.png` $\to$
  `bug_2106_expected_skia_gdi.pdf.0.png`
* `shade_expected_gdi_skia.pdf.0.png` $\to$
  `shade_expected_skia_gdi.pdf.0.png`
* `shade-tensor_expected_gdi_skia.pdf.0.png` $\to$
  `shade-tensor_expected_skia_gdi.pdf.0.png`

### B. Consolidate `_gdi_agg` $\to$ `_gdi` (3 files)
Since `_gdi` is the standard baseline for GDI with AGG:
* `testing/corpus/pdfium/bug_668762_expected_gdi_agg.pdf.0.png` $\to$
  `bug_668762_expected_gdi.pdf.0.png`
* `testing/corpus/fx/path/transparent_expected_gdi_agg.pdf.0.png` $\to$
  `transparent_expected_gdi.pdf.0.png`
* `testing/resources/pixel/single_point_paths_expected_gdi_agg.pdf.0.png` $\to$
  `single_point_paths_expected_gdi.pdf.0.png`

### C. Consolidate `_agg_mac` $\to$ `_mac` (118 files)
* Replace `_agg_mac` with canonical `_mac` (or remove if identical to
  `_mac`).

### D. Consolidate `_agg` $\to$ Baseline (4 files)
* Replace `_agg` with standard unadorned baseline images.

---

## 5. Harness Script Updates

### A. `testing/tools/pngdiffer.py`
Replace hardcoded suffix chains with dynamic orthogonal resolution:

```python
def GetSuffixOrder(platform_name, renderer_name, default_renderer):
  """Computes candidate suffix search order for (renderer, platform)."""
  if renderer_name == 'gdi':
    # GDI is a platform surface that delegates fallback rasterization
    # to the default engine.
    platform = 'gdi'
    renderer = default_renderer
  else:
    platform = platform_name
    renderer = renderer_name

  suffixes = []
  if renderer == 'skia':
    suffixes.append(f'_skia_{platform}')
    # Temporary fallback during transition
    if platform == 'gdi':
      suffixes.append('_gdi_skia')
    suffixes.append('_skia')

  suffixes.append(f'_{platform}')
  suffixes.append('')  # Unadorned baseline
  return tuple(suffixes)
```

### B. `testing/tools/suppressor.py` and `testing/pdfium_test.cc`
* Update `ShowConfig()` in `testing/pdfium_test.cc` to output `RUST_JPEG`,
  `RUST_PNG`, `RUST_BMP`.
* Update `Suppressor` in `testing/tools/suppressor.py` to automatically
  enable `FUZZY_MATCHING` when running under non-standard decoders.

### C. `testing/image_diff/image_diff.cpp` and `testing/embedder_test.cpp`
* Update `--fuzzy` and `CompareBitmapWithFuzzyExpectationSuffix()` to
  evaluate:
  `max_channel_delta <= 3 && mean_squared_error <= 0.05`.

---

## 6. Execution Plan & Repository Boundaries

Because `testing/corpus` is maintained in a dedicated Git repository:

1. **Phase 1 (Main PDFium Repo)**:
   * Update `pngdiffer.py`, `image_diff.cpp`, `suppressor.py`, and
     `embedder_test.cpp` to support `_skia_gdi` and the enhanced fuzzy
     criteria.
   * Rename non-standard files in `testing/resources/pixel/` (`_gdi_skia`
     $\to$ `_skia_gdi`, `_gdi_agg` $\to$ `_gdi`, `_agg_mac`
     $\to$ `_mac`).
2. **Phase 2 (Corpus Submodule Repo)**:
   * Rename the 4 `_gdi_skia` and 2 `_gdi_agg` files in
     `testing/corpus/`.
   * Roll the corpus Git hash in PDFium `DEPS`.
3. **Phase 3 (Cleanup)**:
   * Remove legacy transition aliases (`_gdi_skia`, `_agg_mac`) from
     `pngdiffer.py`.
