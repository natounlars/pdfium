// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/cfx_threadfontcontext.h"

#include <array>
#include <atomic>
#include <map>
#include <memory>
#include <utility>

#include "core/fxcrt/cfx_read_only_span_stream.h"
#include "core/fxcrt/check_op.h"
#include "core/fxge/cfx_face.h"
#include "core/fxge/cfx_standardfont.h"
#include "core/fxge/freetype/fx_freetype.h"

namespace {

constexpr size_t kMaxThreadFaceCacheEntries = 256;

std::atomic<uint64_t> g_font_context_generation = 0;
std::atomic<uint64_t> g_external_faces_generation = 0;

std::unique_ptr<CFX_ThreadFontContext>& FontContextSlot() {
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#endif
  thread_local std::unique_ptr<CFX_ThreadFontContext> context;
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
  return context;
#else
  // Default builds allow serialized API calls to move between threads. Keep
  // the font context process-wide so thread exit cannot release cache entries
  // outside the embedder's serialization boundary. The slot is intentionally
  // leaked; ResetAtQuietPoint() releases all owned font state.
  static auto* const context = new std::unique_ptr<CFX_ThreadFontContext>();
  return *context;
#endif
}

RetainPtr<CFX_Face> CreateBuiltinFace(pdfium::span<const uint8_t> font_data) {
  return CFX_Face::New(
      nullptr, pdfium::MakeRetain<CFX_ReadOnlySpanStream>(font_data), 0);
}

}  // namespace

struct CFX_ThreadFontContext::Storage {
  using FaceCacheKey = std::pair<uintptr_t, uint32_t>;
  using FaceCache = std::map<FaceCacheKey, RetainPtr<CFX_Face>>;

  // Declared first so that it is destroyed after every face cache.
  RetainPtr<CFX_FTLibrary> ft_library;
  std::array<RetainPtr<CFX_Face>, CFX_StandardFont::kNumStandardFonts>
      standard_faces;
  RetainPtr<CFX_Face> generic_sans_face;
  RetainPtr<CFX_Face> generic_serif_face;
  FaceCache face_cache;
};

CFX_ThreadFontContext::CFX_ThreadFontContext(uint64_t generation,
                                             uint64_t external_faces_generation)
    : generation_(generation),
      external_faces_generation_(external_faces_generation),
      storage_(std::make_unique<Storage>()) {}

CFX_ThreadFontContext::~CFX_ThreadFontContext() = default;

// static
CFX_ThreadFontContext& CFX_ThreadFontContext::Get() {
  const uint64_t generation =
      g_font_context_generation.load(std::memory_order_acquire);
  const uint64_t external_faces_generation =
      g_external_faces_generation.load(std::memory_order_acquire);
  std::unique_ptr<CFX_ThreadFontContext>& context = FontContextSlot();
  if (!context) {
    context.reset(
        new CFX_ThreadFontContext(generation, external_faces_generation));
  } else {
    context->ResetIfStale(generation, external_faces_generation);
  }
  return *context;
}

// static
void CFX_ThreadFontContext::TrimExternalFacesForCurrentThread() {
  std::unique_ptr<CFX_ThreadFontContext>& context = FontContextSlot();
  if (context) {
    context->TrimExternalFaces();
  }
}

// static
void CFX_ThreadFontContext::TrimExternalFacesAtQuietPoint() {
  const uint64_t generation =
      g_external_faces_generation.fetch_add(1, std::memory_order_acq_rel) + 1;
  std::unique_ptr<CFX_ThreadFontContext>& context = FontContextSlot();
  if (context) {
    context->TrimExternalFaces();
    context->external_faces_generation_ = generation;
  }
}

// static
void CFX_ThreadFontContext::TrimForCurrentThread() {
  std::unique_ptr<CFX_ThreadFontContext>& context = FontContextSlot();
  if (context) {
    context->Trim();
  }
}

// static
void CFX_ThreadFontContext::ResetForCurrentThread() {
  std::unique_ptr<CFX_ThreadFontContext>& context = FontContextSlot();
  if (context) {
    context->Reset(g_font_context_generation.load(std::memory_order_acquire),
                   g_external_faces_generation.load(std::memory_order_acquire));
  }
}

// static
void CFX_ThreadFontContext::ResetAtQuietPoint() {
  const uint64_t generation =
      g_font_context_generation.fetch_add(1, std::memory_order_acq_rel) + 1;
  std::unique_ptr<CFX_ThreadFontContext>& context = FontContextSlot();
  if (context) {
    context->Reset(generation,
                   g_external_faces_generation.load(std::memory_order_acquire));
  }
}

RetainPtr<CFX_FTLibrary> CFX_ThreadFontContext::GetFTLibrary() {
  if (!storage_->ft_library) {
    storage_->ft_library = pdfium::MakeRetain<CFX_FTLibrary>();
  }
  return storage_->ft_library;
}

RetainPtr<CFX_Face> CFX_ThreadFontContext::GetOrCreateStandardFace(
    size_t index) {
  CHECK_LT(index, storage_->standard_faces.size());
  RetainPtr<CFX_Face>& face = storage_->standard_faces[index];
  if (!face) {
    face = CreateBuiltinFace(CFX_StandardFont::GetFontData(
        static_cast<CFX_StandardFont::Index>(index)));
  }
  return face;
}

RetainPtr<CFX_Face> CFX_ThreadFontContext::GetOrCreateGenericSansFace() {
  if (!storage_->generic_sans_face) {
    storage_->generic_sans_face =
        CreateBuiltinFace(CFX_StandardFont::GetGenericSansFontData());
  }
  return storage_->generic_sans_face;
}

RetainPtr<CFX_Face> CFX_ThreadFontContext::GetOrCreateGenericSerifFace() {
  if (!storage_->generic_serif_face) {
    storage_->generic_serif_face =
        CreateBuiltinFace(CFX_StandardFont::GetGenericSerifFontData());
  }
  return storage_->generic_serif_face;
}

RetainPtr<CFX_Face> CFX_ThreadFontContext::GetOrCreateFace(
    RetainPtr<Retainable> cache_entry,
    RetainPtr<CFX_ReadOnlySpanStream> font_stream,
    uint32_t face_index) {
  const Storage::FaceCacheKey key(
      reinterpret_cast<uintptr_t>(cache_entry.Get()), face_index);
  auto it = storage_->face_cache.find(key);
  if (it != storage_->face_cache.end()) {
    return it->second;
  }

  RetainPtr<CFX_Face> face =
      CFX_Face::New(std::move(cache_entry), std::move(font_stream), face_index);
  if (!face) {
    return nullptr;
  }

  if (storage_->face_cache.size() >= kMaxThreadFaceCacheEntries) {
    storage_->face_cache.erase(storage_->face_cache.begin());
  }
  storage_->face_cache[key] = face;
  return face;
}

void CFX_ThreadFontContext::Trim() {
  TrimExternalFaces();
  storage_->generic_serif_face.Reset();
  storage_->generic_sans_face.Reset();
  storage_->standard_faces = {};
}

void CFX_ThreadFontContext::TrimExternalFaces() {
  storage_->face_cache.clear();
}

void CFX_ThreadFontContext::Reset(uint64_t generation,
                                  uint64_t external_faces_generation) {
  Trim();
  storage_->ft_library.Reset();
  generation_ = generation;
  external_faces_generation_ = external_faces_generation;
}

void CFX_ThreadFontContext::ResetIfStale(uint64_t generation,
                                         uint64_t external_faces_generation) {
  if (generation_ != generation) {
    Reset(generation, external_faces_generation);
  } else if (external_faces_generation_ != external_faces_generation) {
    TrimExternalFaces();
    external_faces_generation_ = external_faces_generation;
  }
}
