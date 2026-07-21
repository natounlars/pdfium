// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/bmp/skia_bmp_decoder.h"

#include <stdint.h>

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "core/fxcodec/bmp/bmp_decoder_delegate.h"
#include "core/fxcodec/cfx_codec_memory.h"
#include "core/fxcodec/fx_codec.h"
#include "core/fxcodec/progressive_decoder_context.h"
#include "core/fxcrt/byteorder.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/span.h"
#include "core/fxcrt/stl_util.h"
#include "core/fxcrt/unowned_ptr.h"
#include "core/fxge/dib/cfx_dibitmap.h"
#include "core/fxge/dib/fx_dib.h"
#include "third_party/skia/experimental/rust_bmp/decoder/SkBmpRustDecoder.h"
#include "third_party/skia/include/codec/SkCodec.h"
#include "third_party/skia/include/core/SkAlphaType.h"
#include "third_party/skia/include/core/SkColorType.h"
#include "third_party/skia/include/core/SkImageInfo.h"
#include "third_party/skia/include/core/SkStream.h"

namespace fxcodec {

namespace {

class CodecMemoryStream final : public SkStream {
 public:
  explicit CodecMemoryStream(RetainPtr<CFX_CodecMemory> codec_memory)
      : codec_memory_(std::move(codec_memory)) {}

  size_t read(void* buffer, size_t size) override {
    uint8_t* bytes = static_cast<uint8_t*>(buffer);
    auto byte_span = UNSAFE_BUFFERS(pdfium::span(bytes, size));
    size_t pos = codec_memory_->GetPosition();
    size_t bytes_read = codec_memory_->ReadBlock(byte_span);
    if (bytes_read > 0 && pos < 14 && pos + bytes_read > 10 &&
        codec_memory_->GetSize() >= 18) {
      auto full_span = codec_memory_->GetBufferSpan();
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
    return bytes_read;
  }

  bool isAtEnd() const override { return codec_memory_->IsEOF(); }

  bool rewind() override { return codec_memory_->Seek(0); }
  bool seek(size_t position) override { return codec_memory_->Seek(position); }
  size_t getPosition() const override { return codec_memory_->GetPosition(); }
  size_t getLength() const override { return codec_memory_->GetSize(); }
  bool hasPosition() const override { return true; }
  bool hasLength() const override { return true; }

 private:
  RetainPtr<CFX_CodecMemory> const codec_memory_;
};

class SkiaBmpContext final : public ProgressiveDecoderContext {
 public:
  explicit SkiaBmpContext(BmpDecoderDelegate* delegate) : delegate_(delegate) {}
  ~SkiaBmpContext() override = default;

  void SetCodecMemory(RetainPtr<CFX_CodecMemory> codec_memory) {
    codec_memory_ = std::move(codec_memory);
  }

  FX_FILESIZE GetAvailInput() const {
    if (!codec_memory_) {
      return 0;
    }
    return codec_memory_->GetSize();
  }

  SkiaBmpDecoder::Status ReadHeader(int32_t* width,
                                    int32_t* height,
                                    bool* tb_flag,
                                    int32_t* components,
                                    pdfium::span<const FX_ARGB>* palette,
                                    CFX_DIBAttribute* pAttribute) {
    if (header_read_) {
      SkImageInfo info = decoder_->getInfo();
      *width = info.width();
      *height = info.height();
      *tb_flag = top_down_;
      *components = components_;
      *palette = {};
      return SkiaBmpDecoder::Status::kSuccess;
    }

    if (!decoder_) {
      if (!codec_memory_ || codec_memory_->GetSize() == 0) {
        return SkiaBmpDecoder::Status::kContinue;
      }
      codec_memory_->Seek(0);
      auto stream = std::make_unique<CodecMemoryStream>(codec_memory_);
      SkCodec::Result result = SkCodec::kSuccess;
      decoder_ = SkBmpRustDecoder::Decode(std::move(stream), &result);
      if (result == SkCodec::kIncompleteInput || !decoder_) {
        codec_memory_->Seek(0);
        decoder_.reset();
        return SkiaBmpDecoder::Status::kContinue;
      }
      if (result != SkCodec::kSuccess) {
        return SkiaBmpDecoder::Status::kFail;
      }
    }

    SkImageInfo info = decoder_->getInfo();
    *width = info.width();
    *height = info.height();

    uint32_t bpp = 24;
    uint32_t bi_size = 40;
    uint32_t bi_compression = 0;
    uint32_t bi_clr_used = 0;
    if (codec_memory_->GetSize() >= 18) {
      uint32_t bi_size_le = 0;
      fxcrt::Copy(full_span_safe().subspan(14u, 4u),
                  pdfium::as_writable_bytes(pdfium::span_from_ref(bi_size_le)));
      bi_size = fxcrt::FromLE32(bi_size_le);
      if (bi_size == 12 && codec_memory_->GetSize() >= 26) {
        uint16_t bit_count_le = 0;
        fxcrt::Copy(
            full_span_safe().subspan(24u, 2u),
            pdfium::as_writable_bytes(pdfium::span_from_ref(bit_count_le)));
        bpp = fxcrt::FromLE16(bit_count_le);
      } else if (bi_size >= 40 && codec_memory_->GetSize() >= 30) {
        uint32_t bi_height_le = 0;
        fxcrt::Copy(
            full_span_safe().subspan(22u, 4u),
            pdfium::as_writable_bytes(pdfium::span_from_ref(bi_height_le)));
        top_down_ = (static_cast<int32_t>(fxcrt::FromLE32(bi_height_le)) < 0);
        uint16_t bit_count_le = 0;
        fxcrt::Copy(
            full_span_safe().subspan(28u, 2u),
            pdfium::as_writable_bytes(pdfium::span_from_ref(bit_count_le)));
        bpp = fxcrt::FromLE16(bit_count_le);
        if (codec_memory_->GetSize() >= 34) {
          uint32_t comp_le = 0;
          fxcrt::Copy(
              full_span_safe().subspan(30u, 4u),
              pdfium::as_writable_bytes(pdfium::span_from_ref(comp_le)));
          bi_compression = fxcrt::FromLE32(comp_le);
        }
        if (codec_memory_->GetSize() >= 50) {
          uint32_t clr_le = 0;
          fxcrt::Copy(full_span_safe().subspan(46u, 4u),
                      pdfium::as_writable_bytes(pdfium::span_from_ref(clr_le)));
          bi_clr_used = fxcrt::FromLE32(clr_le);
        }
      }
    }

    bpp_ = bpp;
    bi_size_ = bi_size;
    bi_compression_ = bi_compression;
    bi_clr_used_ = bi_clr_used;

    *tb_flag = top_down_;
    components_ = (bpp == 32) ? 4 : 3;
    *components = components_;
    *palette = {};
    if (pAttribute) {
      pAttribute->dpi_unit_ = CFX_DIBAttribute::kResUnitMeter;
      pAttribute->x_dpi_ = 0;
      pAttribute->y_dpi_ = 0;
    }
    header_read_ = true;
    return SkiaBmpDecoder::Status::kSuccess;
  }

  SkiaBmpDecoder::Status LoadImage() {
    if (!header_read_ || !decoder_) {
      return SkiaBmpDecoder::Status::kFail;
    }

    if (bpp_ <= 8 && bi_compression_ == 0 && bi_clr_used_ > 0) {
      uint32_t num_colors = bi_clr_used_;
      if (num_colors < (1u << bpp_)) {
        size_t off = 14u + bi_size_ + num_colors * 4u;
        if (codec_memory_->GetSize() >= 14) {
          uint32_t off_bits_le = 0;
          fxcrt::Copy(
              full_span_safe().subspan(10u, 4u),
              pdfium::as_writable_bytes(pdfium::span_from_ref(off_bits_le)));
          uint32_t off_bits = fxcrt::FromLE32(off_bits_le);
          if (off_bits >= off && off_bits <= codec_memory_->GetSize()) {
            off = off_bits;
          }
        }
        auto buf = full_span_safe();
        int width = decoder_->getInfo().width();
        int height = decoder_->getInfo().height();
        size_t row_stride = (static_cast<size_t>(width) * bpp_ + 31) / 32 * 4;
        for (int y = 0; y < height; ++y) {
          size_t row_off = off + static_cast<size_t>(y) * row_stride;
          if (row_off >= buf.size()) {
            break;
          }
          auto row_span = buf.subspan(row_off);
          if (bpp_ == 8) {
            size_t valid_bytes =
                std::min(static_cast<size_t>(width), row_span.size());
            for (size_t x = 0; x < valid_bytes; ++x) {
              if (row_span[x] >= num_colors) {
                return SkiaBmpDecoder::Status::kFail;
              }
            }
          } else if (bpp_ == 4) {
            for (int x = 0; x < width; ++x) {
              size_t byte_idx = static_cast<size_t>(x) / 2;
              if (byte_idx >= row_span.size()) {
                break;
              }
              uint8_t val = (x % 2 == 0) ? (row_span[byte_idx] >> 4)
                                         : (row_span[byte_idx] & 0x0f);
              if (val >= num_colors) {
                return SkiaBmpDecoder::Status::kFail;
              }
            }
          } else if (bpp_ == 1) {
            for (int x = 0; x < width; ++x) {
              size_t byte_idx = static_cast<size_t>(x) / 8;
              if (byte_idx >= row_span.size()) {
                break;
              }
              uint8_t val = (row_span[byte_idx] >> (7 - (x % 8))) & 1;
              if (val >= num_colors) {
                return SkiaBmpDecoder::Status::kFail;
              }
            }
          }
        }
      }
    }

    if (!decode_started_) {
      SkImageInfo dst_info =
          decoder_->getInfo()
              .makeColorType(kBGRA_8888_SkColorType)
              .makeAlphaType(decoder_->getInfo().alphaType());
      size_t row_bytes = dst_info.minRowBytes();
      decoded_image_buf_.resize(dst_info.height() * row_bytes);
      SkCodec::Result result = decoder_->startIncrementalDecode(
          dst_info, decoded_image_buf_.data(), row_bytes);
      if (result == SkCodec::kIncompleteInput) {
        return SkiaBmpDecoder::Status::kContinue;
      }
      if (result != SkCodec::kSuccess) {
        return SkiaBmpDecoder::Status::kFail;
      }
      decode_started_ = true;
    }

    int rows_decoded = 0;
    SkCodec::Result result = decoder_->incrementalDecode(&rows_decoded);

    if (rows_decoded > rows_forwarded_) {
      int width = decoder_->getInfo().width();
      int height = decoder_->getInfo().height();
      size_t src_row_bytes = static_cast<size_t>(width) * 4;
      size_t dst_row_bytes = (components_ == 4)
                                 ? src_row_bytes
                                 : (static_cast<size_t>(width) * 3 + 3) / 4 * 4;
      row_buffer_.resize(dst_row_bytes);

      int start_r = top_down_ ? rows_forwarded_ : (height - rows_decoded);
      int end_r = top_down_ ? rows_decoded : (height - rows_forwarded_);

      for (int r = start_r; r < end_r; ++r) {
        auto src_row =
            pdfium::span(decoded_image_buf_)
                .subspan(static_cast<size_t>(r) * src_row_bytes, src_row_bytes);
        uint32_t dest_row = static_cast<uint32_t>(r);
        ForwardRow(dest_row, src_row, width);
      }
      rows_forwarded_ = rows_decoded;
    }

    if (result == SkCodec::kSuccess) {
      return SkiaBmpDecoder::Status::kSuccess;
    }
    if (result == SkCodec::kIncompleteInput) {
      return SkiaBmpDecoder::Status::kContinue;
    }
    return SkiaBmpDecoder::Status::kFail;
  }

 private:
  pdfium::span<const uint8_t> full_span_safe() const {
    return codec_memory_ ? codec_memory_->GetBufferSpan()
                         : pdfium::span<const uint8_t>();
  }

  void ForwardRow(uint32_t dest_row,
                  pdfium::span<const uint8_t> src_row,
                  int width) {
    if (components_ == 4) {
      delegate_->BmpReadScanline(dest_row, src_row);
    } else {
      for (int x = 0; x < width; ++x) {
        row_buffer_[x * 3 + 0] = src_row[x * 4 + 0];
        row_buffer_[x * 3 + 1] = src_row[x * 4 + 1];
        row_buffer_[x * 3 + 2] = src_row[x * 4 + 2];
      }
      delegate_->BmpReadScanline(dest_row, pdfium::span(row_buffer_));
    }
  }

  UnownedPtr<BmpDecoderDelegate> const delegate_;
  std::unique_ptr<SkCodec> decoder_;
  RetainPtr<CFX_CodecMemory> codec_memory_;
  std::vector<uint8_t> decoded_image_buf_;
  std::vector<uint8_t> row_buffer_;
  int rows_forwarded_ = 0;
  int components_ = 3;
  uint32_t bpp_ = 24;
  uint32_t bi_size_ = 40;
  uint32_t bi_compression_ = 0;
  uint32_t bi_clr_used_ = 0;
  bool top_down_ = false;
  bool header_read_ = false;
  bool decode_started_ = false;
};

}  // namespace

// static
std::unique_ptr<ProgressiveDecoderContext> SkiaBmpDecoder::StartDecode(
    BmpDecoderDelegate* pDelegate) {
  return std::make_unique<SkiaBmpContext>(pDelegate);
}

// static
SkiaBmpDecoder::Status SkiaBmpDecoder::ReadHeader(
    ProgressiveDecoderContext* context,
    int32_t* width,
    int32_t* height,
    bool* tb_flag,
    int32_t* components,
    pdfium::span<const FX_ARGB>* palette,
    CFX_DIBAttribute* pAttribute) {
  auto* ctx = static_cast<SkiaBmpContext*>(context);
  return ctx->ReadHeader(width, height, tb_flag, components, palette,
                         pAttribute);
}

// static
SkiaBmpDecoder::Status SkiaBmpDecoder::LoadImage(
    ProgressiveDecoderContext* context) {
  auto* ctx = static_cast<SkiaBmpContext*>(context);
  return ctx->LoadImage();
}

// static
FX_FILESIZE SkiaBmpDecoder::GetAvailInput(ProgressiveDecoderContext* context) {
  auto* ctx = static_cast<SkiaBmpContext*>(context);
  return ctx->GetAvailInput();
}

// static
bool SkiaBmpDecoder::Input(ProgressiveDecoderContext* context,
                           RetainPtr<CFX_CodecMemory> codec_memory) {
  auto* ctx = static_cast<SkiaBmpContext*>(context);
  ctx->SetCodecMemory(std::move(codec_memory));
  return true;
}

}  // namespace fxcodec
