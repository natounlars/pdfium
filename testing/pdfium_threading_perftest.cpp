// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <latch>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/span.h"
#include "public/cpp/fpdf_scopers.h"
#include "public/fpdfview.h"

#if defined(PDF_USE_PARTITION_ALLOC)
#include "testing/allocator_shim_config.h"
#endif

namespace {

constexpr int kMaxThreads = 256;
constexpr int kMaxIterations = 1000000;
constexpr int kMaxTrials = 100;
constexpr int kMaxBitmapDimension = 16384;
constexpr int64_t kMaxBitmapPixels = 64 * 1024 * 1024;
constexpr uint64_t kFnvOffsetBasis = 14695981039346656037ULL;
constexpr uint64_t kFnvPrime = 1099511628211ULL;

constexpr char kUsage[] =
    "Usage: pdfium_threading_perftest [options] <input.pdf>\n"
    "\n"
    "Options:\n"
    "  --scenario=load_render_close|reuse_document\n"
    "  --workload=fill_only|render_only|fill_and_render\n"
    "  --malloc-thread-cache=off|on\n"
    "  --threads=N             Worker threads (default: 1)\n"
    "  --iterations=N          Timed operations per thread (default: 20)\n"
    "  --warmup=N              Untimed operations per thread (default: 2)\n"
    "  --trials=N              Timed trials (default: 5)\n"
    "  --page=N                Zero-based page index (default: 0)\n"
    "  --help\n";

enum class Scenario {
  kLoadRenderClose,
  kReuseDocument,
};

enum class Workload {
  kFillOnly,
  kRenderOnly,
  kFillAndRender,
};

enum class MallocThreadCacheMode {
  kOff,
  kOn,
};

struct Options {
  Scenario scenario = Scenario::kReuseDocument;
  Workload workload = Workload::kFillAndRender;
  MallocThreadCacheMode malloc_thread_cache = MallocThreadCacheMode::kOff;
  int threads = 1;
  int iterations = 20;
  int warmup_iterations = 2;
  int trials = 5;
  int page_index = 0;
  std::string input_path;
};

struct RenderState {
  ScopedFPDFDocument document;
  ScopedFPDFPage page;
  ScopedFPDFBitmap bitmap;
  int width = 0;
  int height = 0;
};

struct RenderedPageInfo {
  uint64_t checksum = 0;
  int width = 0;
  int height = 0;
};

struct WorkerResult {
  RenderedPageInfo page_info;
  std::string error;
};

struct TrialMeasurement {
  double wall_time_ms = 0;
  RenderedPageInfo page_info;
};

struct BenchmarkResult {
  std::vector<double> wall_times_ms;
  double median_wall_time_ms = 0;
  double operations_per_second = 0;
  RenderedPageInfo page_info;
};

class ScopedPDFiumLibrary final {
 public:
  ScopedPDFiumLibrary() {
    FPDF_LIBRARY_CONFIG config = {};
    config.version = 2;
    FPDF_InitLibraryWithConfig(&config);
  }

  ~ScopedPDFiumLibrary() { FPDF_DestroyLibrary(); }

  ScopedPDFiumLibrary(const ScopedPDFiumLibrary&) = delete;
  ScopedPDFiumLibrary& operator=(const ScopedPDFiumLibrary&) = delete;
};

std::string_view ScenarioName(Scenario scenario) {
  switch (scenario) {
    case Scenario::kLoadRenderClose:
      return "load_render_close";
    case Scenario::kReuseDocument:
      return "reuse_document";
  }
  return {};
}

std::string_view WorkloadName(Workload workload) {
  switch (workload) {
    case Workload::kFillOnly:
      return "fill_only";
    case Workload::kRenderOnly:
      return "render_only";
    case Workload::kFillAndRender:
      return "fill_and_render";
  }
  return {};
}

std::string_view MallocThreadCacheModeName(MallocThreadCacheMode mode) {
  switch (mode) {
    case MallocThreadCacheMode::kOff:
      return "off";
    case MallocThreadCacheMode::kOn:
      return "on";
  }
  return {};
}

std::optional<std::string_view> GetSwitchValue(std::string_view argument,
                                               std::string_view name) {
  if (!argument.starts_with(name)) {
    return std::nullopt;
  }
  return argument.substr(name.size());
}

bool ParseInteger(std::string_view value,
                  int minimum,
                  int maximum,
                  int* result) {
  if (value.empty()) {
    return false;
  }

  std::istringstream stream{std::string(value)};
  int parsed = 0;
  char trailing = '\0';
  if (!(stream >> parsed) || (stream >> trailing) || parsed < minimum ||
      parsed > maximum) {
    return false;
  }

  *result = parsed;
  return true;
}

bool ParseOptions(const std::vector<std::string_view>& arguments,
                  Options* options,
                  bool* show_help,
                  std::string* error) {
  for (std::string_view argument : arguments) {
    if (argument == "--help") {
      *show_help = true;
      continue;
    }

    if (std::optional<std::string_view> value =
            GetSwitchValue(argument, "--scenario=")) {
      if (*value == "load_render_close") {
        options->scenario = Scenario::kLoadRenderClose;
      } else if (*value == "reuse_document") {
        options->scenario = Scenario::kReuseDocument;
      } else {
        *error = "Invalid --scenario value.";
        return false;
      }
      continue;
    }

    if (std::optional<std::string_view> value =
            GetSwitchValue(argument, "--workload=")) {
      if (*value == "fill_only") {
        options->workload = Workload::kFillOnly;
      } else if (*value == "render_only") {
        options->workload = Workload::kRenderOnly;
      } else if (*value == "fill_and_render") {
        options->workload = Workload::kFillAndRender;
      } else {
        *error = "Invalid --workload value.";
        return false;
      }
      continue;
    }

    if (std::optional<std::string_view> value =
            GetSwitchValue(argument, "--malloc-thread-cache=")) {
      if (*value == "off") {
        options->malloc_thread_cache = MallocThreadCacheMode::kOff;
      } else if (*value == "on") {
        options->malloc_thread_cache = MallocThreadCacheMode::kOn;
      } else {
        *error = "Invalid --malloc-thread-cache value.";
        return false;
      }
      continue;
    }

    struct IntegerSwitch {
      std::string_view name;
      int minimum;
      int maximum;
      int* destination;
    };
    const IntegerSwitch integer_switches[] = {
        {"--threads=", 1, kMaxThreads, &options->threads},
        {"--iterations=", 1, kMaxIterations, &options->iterations},
        {"--warmup=", 0, kMaxIterations, &options->warmup_iterations},
        {"--trials=", 1, kMaxTrials, &options->trials},
        {"--page=", 0, kMaxIterations, &options->page_index},
    };
    bool matched_integer_switch = false;
    for (const IntegerSwitch& integer_switch : integer_switches) {
      std::optional<std::string_view> value =
          GetSwitchValue(argument, integer_switch.name);
      if (!value.has_value()) {
        continue;
      }
      if (!ParseInteger(*value, integer_switch.minimum, integer_switch.maximum,
                        integer_switch.destination)) {
        *error = "Invalid value for " + std::string(integer_switch.name);
        return false;
      }
      matched_integer_switch = true;
      break;
    }
    if (matched_integer_switch) {
      continue;
    }

    if (argument.starts_with("--")) {
      *error = "Unknown option: " + std::string(argument);
      return false;
    }
    if (!options->input_path.empty()) {
      *error = "Only one input PDF may be specified.";
      return false;
    }
    options->input_path = argument;
  }

  if (!*show_help && options->input_path.empty()) {
    *error = "No input PDF specified.";
    return false;
  }

  if (options->scenario == Scenario::kLoadRenderClose &&
      options->workload != Workload::kFillAndRender) {
    *error =
        "--scenario=load_render_close requires --workload=fill_and_render.";
    return false;
  }

#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  if (options->threads > 1) {
    *error =
        "--threads greater than 1 requires "
        "pdf_enable_independent_document_threads=true.";
    return false;
  }
#endif

  return true;
}

bool ConfigureMallocThreadCache(const Options& options, std::string* error) {
  if (options.malloc_thread_cache == MallocThreadCacheMode::kOff) {
    return true;
  }

#if defined(PDF_USE_PARTITION_ALLOC)
  if (pdfium::EnablePartitionAllocMallocThreadCacheForTest()) {
    return true;
  }
#endif

  *error = "--malloc-thread-cache=on is unsupported by this benchmark build.";
  return false;
}

bool ReadInputFile(const std::string& path,
                   std::vector<char>* contents,
                   std::string* error) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    *error = "Unable to open input PDF: " + path;
    return false;
  }

  contents->assign(std::istreambuf_iterator<char>(input),
                   std::istreambuf_iterator<char>());
  if (input.bad()) {
    *error = "Unable to read input PDF: " + path;
    return false;
  }
  if (contents->empty()) {
    *error = "Input PDF is empty: " + path;
    return false;
  }
  return true;
}

std::string LastPDFiumError(std::string_view operation) {
  return std::string(operation) +
         " failed (FPDF_GetLastError=" + std::to_string(FPDF_GetLastError()) +
         ").";
}

std::optional<RenderState> CreateRenderState(
    const std::vector<char>& pdf_contents,
    int page_index,
    std::string* error) {
  RenderState state;
  state.document.reset(FPDF_LoadMemDocument64(
      pdf_contents.data(), pdf_contents.size(), /*password=*/nullptr));
  if (!state.document) {
    *error = LastPDFiumError("FPDF_LoadMemDocument64");
    return std::nullopt;
  }

  state.page.reset(FPDF_LoadPage(state.document.get(), page_index));
  if (!state.page) {
    *error = LastPDFiumError("FPDF_LoadPage");
    return std::nullopt;
  }

  const double width = std::ceil(FPDF_GetPageWidthF(state.page.get()));
  const double height = std::ceil(FPDF_GetPageHeightF(state.page.get()));
  if (!std::isfinite(width) || !std::isfinite(height) || width <= 0 ||
      height <= 0 || width > kMaxBitmapDimension ||
      height > kMaxBitmapDimension || width * height > kMaxBitmapPixels) {
    *error = "Page dimensions are invalid or exceed the benchmark limit.";
    return std::nullopt;
  }
  state.width = static_cast<int>(width);
  state.height = static_cast<int>(height);

  state.bitmap.reset(FPDFBitmap_Create(state.width, state.height, /*alpha=*/1));
  if (!state.bitmap) {
    *error = "FPDFBitmap_Create failed.";
    return std::nullopt;
  }
  return state;
}

bool FillBitmap(RenderState* state, std::string* error) {
  if (!FPDFBitmap_FillRect(state->bitmap.get(), 0, 0, state->width,
                           state->height, 0xFFFFFFFF)) {
    *error = "FPDFBitmap_FillRect failed.";
    return false;
  }
  return true;
}

void RenderPage(RenderState* state) {
  FPDF_RenderPageBitmap(state->bitmap.get(), state->page.get(), 0, 0,
                        state->width, state->height, /*rotate=*/0, FPDF_ANNOT);
}

bool RunWorkload(RenderState* state, Workload workload, std::string* error) {
  if (workload != Workload::kRenderOnly && !FillBitmap(state, error)) {
    return false;
  }
  if (workload != Workload::kFillOnly) {
    RenderPage(state);
  }
  return true;
}

bool HashBitmap(const RenderState& state,
                uint64_t* checksum,
                std::string* error) {
  const int stride = FPDFBitmap_GetStride(state.bitmap.get());
  void* buffer = FPDFBitmap_GetBuffer(state.bitmap.get());
  if (stride <= 0 || !buffer) {
    *error = "Unable to read rendered bitmap.";
    return false;
  }

  const size_t size = static_cast<size_t>(stride) * state.height;
  const auto bytes =
      UNSAFE_TODO(pdfium::span(static_cast<const uint8_t*>(buffer), size));
  uint64_t hash = kFnvOffsetBasis;
  for (uint8_t byte : bytes) {
    hash ^= byte;
    hash *= kFnvPrime;
  }
  *checksum = hash;
  return true;
}

bool LoadRenderClose(const std::vector<char>& pdf_contents,
                     int page_index,
                     RenderedPageInfo* page_info,
                     std::string* error) {
  std::optional<RenderState> state =
      CreateRenderState(pdf_contents, page_index, error);
  if (!state || !RunWorkload(&*state, Workload::kFillAndRender, error)) {
    return false;
  }

  if (page_info) {
    page_info->width = state->width;
    page_info->height = state->height;
    if (!HashBitmap(*state, &page_info->checksum, error)) {
      return false;
    }
  }
  return true;
}

void RunWorker(const Options& options,
               const std::vector<char>& pdf_contents,
               std::latch* ready,
               std::latch* start,
               std::latch* done,
               std::latch* postprocess,
               WorkerResult* result) {
  std::optional<RenderState> reusable_state;
  if (options.scenario == Scenario::kReuseDocument) {
    reusable_state =
        CreateRenderState(pdf_contents, options.page_index, &result->error);
    if (reusable_state && options.workload == Workload::kRenderOnly) {
      FillBitmap(&*reusable_state, &result->error);
    }
  }

  for (int i = 0; i < options.warmup_iterations && result->error.empty(); ++i) {
    if (options.scenario == Scenario::kLoadRenderClose) {
      LoadRenderClose(pdf_contents, options.page_index, /*page_info=*/nullptr,
                      &result->error);
    } else if (reusable_state) {
      RunWorkload(&*reusable_state, options.workload, &result->error);
    }
  }

  ready->count_down();
  start->wait();

  for (int i = 0; i < options.iterations && result->error.empty(); ++i) {
    if (options.scenario == Scenario::kLoadRenderClose) {
      LoadRenderClose(pdf_contents, options.page_index, /*page_info=*/nullptr,
                      &result->error);
    } else if (reusable_state) {
      RunWorkload(&*reusable_state, options.workload, &result->error);
    }
  }
  done->count_down();
  postprocess->wait();

  if (!result->error.empty()) {
    return;
  }
  if (options.scenario == Scenario::kLoadRenderClose) {
    LoadRenderClose(pdf_contents, options.page_index, &result->page_info,
                    &result->error);
    return;
  }

  result->page_info.width = reusable_state->width;
  result->page_info.height = reusable_state->height;
  HashBitmap(*reusable_state, &result->page_info.checksum, &result->error);
}

bool RunTrial(const Options& options,
              const std::vector<char>& pdf_contents,
              TrialMeasurement* measurement,
              std::string* error) {
  std::latch ready(options.threads);
  std::latch start(1);
  std::latch done(options.threads);
  std::latch postprocess(1);
  std::vector<WorkerResult> results(options.threads);
  std::vector<std::thread> workers;
  workers.reserve(options.threads);
  for (int i = 0; i < options.threads; ++i) {
    workers.emplace_back(RunWorker, std::cref(options), std::cref(pdf_contents),
                         &ready, &start, &done, &postprocess, &results[i]);
  }

  ready.wait();
  const auto begin = std::chrono::steady_clock::now();
  start.count_down();
  done.wait();
  const auto end = std::chrono::steady_clock::now();
  postprocess.count_down();

  for (std::thread& worker : workers) {
    worker.join();
  }

  for (size_t i = 0; i < results.size(); ++i) {
    if (!results[i].error.empty()) {
      *error = "Worker " + std::to_string(i) + ": " + results[i].error;
      return false;
    }
    if (results[i].page_info.width != results[0].page_info.width ||
        results[i].page_info.height != results[0].page_info.height) {
      *error = "Workers produced inconsistent page dimensions.";
      return false;
    }
    if (results[i].page_info.checksum != results[0].page_info.checksum) {
      *error = "Workers produced inconsistent rendered output.";
      return false;
    }
  }

  measurement->wall_time_ms =
      std::chrono::duration<double, std::milli>(end - begin).count();
  measurement->page_info = results[0].page_info;
  return true;
}

double Median(std::vector<double> values) {
  std::sort(values.begin(), values.end());
  const size_t midpoint = values.size() / 2;
  if (values.size() % 2 == 1) {
    return values[midpoint];
  }
  return (values[midpoint - 1] + values[midpoint]) / 2;
}

bool RunBenchmark(const Options& options,
                  const std::vector<char>& pdf_contents,
                  BenchmarkResult* result,
                  std::string* error) {
  std::optional<uint64_t> expected_checksum;
  for (int trial = 0; trial < options.trials; ++trial) {
    TrialMeasurement measurement;
    if (!RunTrial(options, pdf_contents, &measurement, error)) {
      return false;
    }
    if (expected_checksum.has_value() &&
        measurement.page_info.checksum != *expected_checksum) {
      *error = "Rendered checksum changed between trials.";
      return false;
    }
    expected_checksum = measurement.page_info.checksum;
    result->wall_times_ms.push_back(measurement.wall_time_ms);
    result->page_info = measurement.page_info;
  }

  result->median_wall_time_ms = Median(result->wall_times_ms);
  if (!std::isfinite(result->median_wall_time_ms) ||
      result->median_wall_time_ms <= 0) {
    *error = "Measured wall time is not positive and finite.";
    return false;
  }
  const int64_t total_operations =
      static_cast<int64_t>(options.threads) * options.iterations;
  result->operations_per_second =
      total_operations * 1000.0 / result->median_wall_time_ms;
  return true;
}

void WriteJSONString(std::ostream& output, std::string_view value) {
  output << '"';
  for (unsigned char character : value) {
    switch (character) {
      case '"':
        output << "\\\"";
        break;
      case '\\':
        output << "\\\\";
        break;
      case '\b':
        output << "\\b";
        break;
      case '\f':
        output << "\\f";
        break;
      case '\n':
        output << "\\n";
        break;
      case '\r':
        output << "\\r";
        break;
      case '\t':
        output << "\\t";
        break;
      default:
        if (character < 0x20) {
          output << "\\u00" << std::hex << std::setw(2) << std::setfill('0')
                 << static_cast<int>(character) << std::dec
                 << std::setfill(' ');
        } else {
          output << character;
        }
    }
  }
  output << '"';
}

void WriteResult(const Options& options, const BenchmarkResult& result) {
  const int64_t total_operations =
      static_cast<int64_t>(options.threads) * options.iterations;
  std::cout << "{\n  \"schema_version\": 1,\n"
            << "  \"benchmark\": \"pdfium_independent_document_threads\",\n"
            << "  \"scenario\": ";
  WriteJSONString(std::cout, ScenarioName(options.scenario));
  std::cout << ",\n  \"workload\": ";
  WriteJSONString(std::cout, WorkloadName(options.workload));
  std::cout << ",\n  \"malloc_thread_cache\": ";
  WriteJSONString(std::cout,
                  MallocThreadCacheModeName(options.malloc_thread_cache));
  std::cout << ",\n  \"input\": ";
  WriteJSONString(std::cout, options.input_path);
  std::cout << ",\n  \"page_index\": " << options.page_index
            << ",\n  \"bitmap_width\": " << result.page_info.width
            << ",\n  \"bitmap_height\": " << result.page_info.height
            << ",\n  \"render_flags\": "
            << (options.workload == Workload::kFillOnly ? 0 : FPDF_ANNOT)
            << ",\n  \"bitmap_alpha\": true,\n"
#if defined(PDF_USE_SKIA)
            << "  \"renderer\": \"skia\",\n"
#else
            << "  \"renderer\": \"agg\",\n"
#endif
            << "  \"font_backend\": \"freetype\",\n"
#if defined(NDEBUG)
            << "  \"debug_build\": false,\n"
#else
            << "  \"debug_build\": true,\n"
#endif
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
            << "  \"independent_document_threads\": true,\n"
#else
            << "  \"independent_document_threads\": false,\n"
#endif
            << "  \"threads\": " << options.threads
            << ",\n  \"iterations_per_thread\": " << options.iterations
            << ",\n  \"warmup_iterations_per_thread\": "
            << options.warmup_iterations
            << ",\n  \"trials\": " << options.trials
            << ",\n  \"operations_per_trial\": " << total_operations
            << ",\n  \"wall_time_unit\": \"ms\",\n"
            << "  \"wall_time_ms\": [";
  for (size_t i = 0; i < result.wall_times_ms.size(); ++i) {
    if (i > 0) {
      std::cout << ", ";
    }
    std::cout << std::fixed << std::setprecision(3) << result.wall_times_ms[i];
  }
  std::cout << "],\n  \"median_wall_time_ms\": " << std::fixed
            << std::setprecision(3) << result.median_wall_time_ms
            << ",\n  \"operations_per_second\": " << std::fixed
            << std::setprecision(3) << result.operations_per_second
            << ",\n  \"checksum\": \"0x" << std::hex << std::setw(16)
            << std::setfill('0') << result.page_info.checksum << std::dec
            << std::setfill(' ') << "\"\n}\n";
}

}  // namespace

int main(int argc, const char* argv[]) {
#if defined(PDF_USE_PARTITION_ALLOC)
  pdfium::ConfigurePartitionAllocShimPartitionForTest();
#endif

  std::vector<std::string_view> arguments;
  arguments.reserve(argc > 1 ? argc - 1 : 0);
  for (int i = 1; i < argc; ++i) {
    arguments.emplace_back(UNSAFE_TODO(argv[i]));
  }

  Options options;
  bool show_help = false;
  std::string error;
  if (!ParseOptions(arguments, &options, &show_help, &error)) {
    std::cerr << error << "\n\n" << kUsage;
    return 1;
  }
  if (show_help) {
    std::cout << kUsage;
    return 0;
  }
  if (!ConfigureMallocThreadCache(options, &error)) {
    std::cerr << error << '\n';
    return 1;
  }

  std::vector<char> pdf_contents;
  if (!ReadInputFile(options.input_path, &pdf_contents, &error)) {
    std::cerr << error << '\n';
    return 1;
  }

  ScopedPDFiumLibrary library;
  BenchmarkResult result;
  if (!RunBenchmark(options, pdf_contents, &result, &error)) {
    std::cerr << error << '\n';
    return 1;
  }
  WriteResult(options, result);
  return 0;
}
