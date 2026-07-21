// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/skia/codec_memory_sk_stream.h"

#include <stddef.h>
#include <stdint.h>

#include <utility>

#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcrt/byteorder.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "core/fxcrt/stl_util.h"

CodecMemorySkStream::CodecMemorySkStream(
    RetainPtr<CFX_CodecMemory> codec_memory)
    : codec_memory_(std::move(codec_memory)) {}

CodecMemorySkStream::~CodecMemorySkStream() = default;

size_t CodecMemorySkStream::read(void* buffer, size_t size) {
  // SAFETY: Relying on the caller to pass correct `buffer` and `size`.
  uint8_t* bytes = static_cast<uint8_t*>(buffer);
  auto byte_span = UNSAFE_BUFFERS(pdfium::span(bytes, size));
  size_t pos = codec_memory_->GetPosition();
  size_t bytes_read = codec_memory_->ReadBlock(byte_span);
  if (bytes_read > 0 && pos < 14 && pos + bytes_read > 10 &&
      codec_memory_->GetSize() >= 18) {
    auto full_span = codec_memory_->GetBufferSpan();
    if (full_span.size() >= 2 && full_span[0] == 'B' && full_span[1] == 'M') {
      uint32_t bi_size_le = 0;
      fxcrt::Copy(full_span.subspan(14u, 4u),
                  pdfium::as_writable_bytes(pdfium::span_from_ref(bi_size_le)));
      uint32_t bi_size = fxcrt::FromLE32(bi_size_le);
      uint32_t min_off = 14u + bi_size;
      uint32_t off_bits_le = 0;
      fxcrt::Copy(
          full_span.subspan(10u, 4u),
          pdfium::as_writable_bytes(pdfium::span_from_ref(off_bits_le)));
      uint32_t off_bits = fxcrt::FromLE32(off_bits_le);
      if (off_bits < min_off && min_off <= codec_memory_->GetSize()) {
        uint8_t clamped[4] = {
            static_cast<uint8_t>(min_off),
            static_cast<uint8_t>(min_off >> 8),
            static_cast<uint8_t>(min_off >> 16),
            static_cast<uint8_t>(min_off >> 24),
        };
        auto clamped_span = pdfium::span(clamped);
        for (size_t i = 0; i < 4; ++i) {
          size_t file_idx = 10 + i;
          if (file_idx >= pos && file_idx < pos + bytes_read) {
            byte_span[file_idx - pos] = clamped_span[i];
          }
        }
      }
    }
  }
  return bytes_read;
}

bool CodecMemorySkStream::isAtEnd() const {
  return codec_memory_->IsEOF();
}

bool CodecMemorySkStream::rewind() {
  return codec_memory_->Seek(0);
}

bool CodecMemorySkStream::seek(size_t position) {
  return codec_memory_->Seek(position);
}

size_t CodecMemorySkStream::getPosition() const {
  return codec_memory_->GetPosition();
}

size_t CodecMemorySkStream::getLength() const {
  return codec_memory_->GetSize();
}

bool CodecMemorySkStream::hasPosition() const {
  return true;
}

bool CodecMemorySkStream::hasLength() const {
  return true;
}
