// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXGE_DIB_CSTRETCHENGINE_HWY_H_
#define CORE_FXGE_DIB_CSTRETCHENGINE_HWY_H_

#include <stddef.h>
#include <stdint.h>

#include "core/fxcrt/span.h"
#include "core/fxge/dib/cstretchengine.h"

// Resamples a run of groups' destination columns, 4 per group, in one call:
// for each group, exactly the scalar arithmetic the per-column path performs
// for the same columns (see PlanHorzGroups() and the callers in
// ContinueStretchHorz()): gather each tap's source bytes via the group's
// precomputed index plan, multiply by the tap weight, accumulate across taps
// in the same order, and write kBpp bytes per column. kBpp == 1 writes a
// single 8bpp byte; kBpp == 3 or 4 writes interleaved B, G, R and, for 4,
// leaves a 4th byte untouched, as the per-column path does.
//
// `groups` must be non-empty. Processes groups.front(), then each following
// group whose dest_col is the previous one's plus 4 -- a run of consecutive
// destination columns, so the output for the whole run is contiguous, 4*kBpp
// bytes per group from `dest_bytes` on -- and stops at the first gap or the
// end. Returns the number of groups processed (at least 1); the caller
// advances by that many groups and 4 times that many columns. Handling the
// whole run in one call keeps the per-call cost (the runtime target
// selection below, and the call itself) off the per-group path.
//
// Implemented with Highway (see cstretchengine_hwy.cc) so the same source
// compiles to every target PDFium builds for, selecting at runtime among
// whichever instruction set is available. `group.taps` and `group.wide`
// select among 4 internal code paths once per group of 4 columns, not once
// per column.
//
// cstretchengine_hwy.cc fully specializes exactly the three kBpp values
// ContinueStretchHorz() calls: 1 (k8BppTo8Bpp), and 3 or 4
// (kManyBpptoManyBpp's kBgr/kBgrx destinations). This declaration has no
// definition of its own and no other instantiation is valid.
template <int kBpp>
size_t StretchHorzRunSimd(pdfium::span<const StretchHorzGroup> groups,
                          const uint8_t* window_bytes,
                          uint8_t* dest_bytes);

// Same contract as StretchHorzRunSimd<4>(), for kManyBpptoManyBppWithAlpha:
// source and destination are always 4-byte BGRA, and each tap's
// contribution is `weight * src.alpha / 255`, not just `weight`, so this
// isn't a specialization of the template above -- it has its own kernel
// (cstretchengine_hwy.cc) that computes that per-lane divide, and it writes
// all 4 bytes of each destination pixel.
size_t StretchHorzRunAlphaSimd(pdfium::span<const StretchHorzGroup> groups,
                               const uint8_t* window_bytes,
                               uint8_t* dest_bytes);

// Same contract as StretchHorzRunSimd<1>(), for k1BppTo8Bpp/k1BppToManyBpp:
// the source is a 1-bit-per-pixel bitmap, so each tap's "byte" is really one
// bit of a gathered byte, at the position group.bit_shift[t][k] records.
// Extracts that bit with a per-lane variable shift, multiplies by the tap's
// precomputed weight*255, and accumulates -- the vector equivalent of the
// per-column path's `if (bit set) dest_a += weights[i] * 255`. Writes a
// single 8bpp byte per column.
size_t StretchHorzRunBitSimd(pdfium::span<const StretchHorzGroup> groups,
                             const uint8_t* window_bytes,
                             uint8_t* dest_bytes);

#endif  // CORE_FXGE_DIB_CSTRETCHENGINE_HWY_H_
