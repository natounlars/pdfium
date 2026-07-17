// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXGE_CFX_THREADFONTCONTEXT_H_
#define CORE_FXGE_CFX_THREADFONTCONTEXT_H_

#include <stddef.h>
#include <stdint.h>

#include <memory>

#include "core/fxcrt/retain_ptr.h"

class CFX_Face;
class CFX_FTLibrary;
class CFX_ReadOnlySpanStream;

// Owns mutable font state for the current font execution context. Independent
// document builds use one context per thread. Default builds use a process-wide
// context under their existing caller-serialization contract.
class CFX_ThreadFontContext final {
 public:
  ~CFX_ThreadFontContext();

  static CFX_ThreadFontContext& Get();

  // Drops external faces from the current font execution context while
  // preserving built-in faces and its FreeType library.
  static void TrimExternalFacesForCurrentThread();

  // Invalidates external faces in every font execution context. The current
  // context trims immediately; other thread-local contexts trim on next access.
  static void TrimExternalFacesAtQuietPoint();

  // Drops reusable faces without discarding the current context's FreeType
  // library.
  // Existing face owners remain valid because each face retains its
  // dependencies.
  static void TrimForCurrentThread();

  // Drops all state owned by the current context. State is recreated lazily.
  static void ResetForCurrentThread();

  // Invalidates every context at a process-wide lifecycle quiet point. The
  // current context resets immediately; other thread-local contexts reset on
  // next access.
  static void ResetAtQuietPoint();

  RetainPtr<CFX_FTLibrary> GetFTLibrary();
  RetainPtr<CFX_Face> GetOrCreateStandardFace(size_t index);
  RetainPtr<CFX_Face> GetOrCreateGenericSansFace();
  RetainPtr<CFX_Face> GetOrCreateGenericSerifFace();
  RetainPtr<CFX_Face> GetOrCreateFace(
      RetainPtr<Retainable> cache_entry,
      RetainPtr<CFX_ReadOnlySpanStream> font_stream,
      uint32_t face_index);

 private:
  struct Storage;

  CFX_ThreadFontContext(uint64_t generation,
                        uint64_t external_faces_generation);

  void Trim();
  void TrimExternalFaces();
  void Reset(uint64_t generation, uint64_t external_faces_generation);
  void ResetIfStale(uint64_t generation, uint64_t external_faces_generation);

  uint64_t generation_;
  uint64_t external_faces_generation_;
  std::unique_ptr<Storage> storage_;
};

#endif  // CORE_FXGE_CFX_THREADFONTCONTEXT_H_
