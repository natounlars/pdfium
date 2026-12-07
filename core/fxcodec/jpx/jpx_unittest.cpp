// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <limits.h>
#include <stdint.h>

#include <algorithm>
#include <array>
#include <limits>
#include <memory>
#include <type_traits>
#include <vector>

#include "core/fxcodec/jpx/cjpx_decoder.h"
#include "core/fxcodec/jpx/jpx_decode_utils.h"
#include "core/fxcrt/fx_memcpy_wrappers.h"
#include "core/fxcrt/fx_memory.h"
#include "testing/gtest/include/gtest/gtest.h"
#if !defined(USE_SYSTEM_LIBOPENJPEG2)
// Include with C++ linkage before extern "C" pulls it in via opj_includes.h.
#if defined(_MSC_VER)
#include <intrin.h>
#endif
#define OPJ_SKIP_POISON
extern "C" {
#include "third_party/libopenjpeg/src/opj_includes.h"
}
#endif
#include "third_party/libopenjpeg/src/opj_malloc.h"

namespace fxcodec {

namespace {

constexpr OPJ_OFF_T kSkipError = static_cast<OPJ_OFF_T>(-1);
constexpr OPJ_SIZE_T kReadError = static_cast<OPJ_SIZE_T>(-1);

constexpr auto kStreamData = std::to_array<const uint8_t>({
    // clang-format off
    0x00, 0x01, 0x02, 0x03,
    0x84, 0x85, 0x86, 0x87,  // Include some hi-bytes, too.
    // clang-format on
});

}  // namespace

TEST(fxcodec, DecodeDataNullDecodeData) {
  uint8_t buffer[16];
  DecodeData* ptr = nullptr;

  // Error codes, not segvs, should callers pass us a nullptr pointer.
  EXPECT_EQ(kReadError, opj_read_from_memory(buffer, sizeof(buffer), ptr));
  EXPECT_EQ(kSkipError, opj_skip_from_memory(1, ptr));
  EXPECT_FALSE(opj_seek_from_memory(1, ptr));
}

TEST(fxcodec, DecodeDataNullStream) {
  DecodeData dd;
  uint8_t buffer[16];

  // Reads of size 0 do nothing but return an error code.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 0, &dd));
  EXPECT_EQ(0xbd, buffer[0]);

  // Reads of nonzero size do nothing but return an error code.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_EQ(kReadError, opj_read_from_memory(buffer, sizeof(buffer), &dd));
  EXPECT_EQ(0xbd, buffer[0]);

  // Skips of size 0 always return an error code.
  EXPECT_EQ(kSkipError, opj_skip_from_memory(0, &dd));

  // Skips of nonzero size always return an error code.
  EXPECT_EQ(kSkipError, opj_skip_from_memory(1, &dd));

  // Seeks to 0 offset return in error.
  EXPECT_FALSE(opj_seek_from_memory(0, &dd));

  // Seeks to non-zero offsets return in error.
  EXPECT_FALSE(opj_seek_from_memory(1, &dd));
}

TEST(fxcodec, DecodeDataZeroSize) {
  static constexpr pdfium::span<const uint8_t> kEmptySpan;
  DecodeData dd(kEmptySpan);
  uint8_t buffer[16];

  // Reads of size 0 do nothing but return an error code.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 0, &dd));
  EXPECT_EQ(0xbd, buffer[0]);

  // Reads of nonzero size do nothing but return an error code.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_EQ(kReadError, opj_read_from_memory(buffer, sizeof(buffer), &dd));
  EXPECT_EQ(0xbd, buffer[0]);

  // Skips of size 0 always return an error code.
  EXPECT_EQ(kSkipError, opj_skip_from_memory(0, &dd));

  // Skips of nonzero size always return an error code.
  EXPECT_EQ(kSkipError, opj_skip_from_memory(1, &dd));

  // Seeks to 0 offset return in error.
  EXPECT_FALSE(opj_seek_from_memory(0, &dd));

  // Seeks to non-zero offsets return in error.
  EXPECT_FALSE(opj_seek_from_memory(1, &dd));
}

TEST(fxcodec, DecodeDataReadInBounds) {
  uint8_t buffer[16];
  {
    DecodeData dd(kStreamData);

    // Exact sized read in a single call.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(8u, opj_read_from_memory(buffer, sizeof(buffer), &dd));
    EXPECT_EQ(0x00, buffer[0]);
    EXPECT_EQ(0x01, buffer[1]);
    EXPECT_EQ(0x02, buffer[2]);
    EXPECT_EQ(0x03, buffer[3]);
    EXPECT_EQ(0x84, buffer[4]);
    EXPECT_EQ(0x85, buffer[5]);
    EXPECT_EQ(0x86, buffer[6]);
    EXPECT_EQ(0x87, buffer[7]);
    EXPECT_EQ(0xbd, buffer[8]);
  }
  {
    DecodeData dd(kStreamData);

    // Simple read.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(2u, opj_read_from_memory(buffer, 2, &dd));
    EXPECT_EQ(0x00, buffer[0]);
    EXPECT_EQ(0x01, buffer[1]);
    EXPECT_EQ(0xbd, buffer[2]);

    // Read of size 0 doesn't affect things.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(0u, opj_read_from_memory(buffer, 0, &dd));
    EXPECT_EQ(0xbd, buffer[0]);

    // Read exactly up to end of data.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(6u, opj_read_from_memory(buffer, 6, &dd));
    EXPECT_EQ(0x02, buffer[0]);
    EXPECT_EQ(0x03, buffer[1]);
    EXPECT_EQ(0x84, buffer[2]);
    EXPECT_EQ(0x85, buffer[3]);
    EXPECT_EQ(0x86, buffer[4]);
    EXPECT_EQ(0x87, buffer[5]);
    EXPECT_EQ(0xbd, buffer[6]);

    // Read of size 0 at EOF is still an error.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 0, &dd));
    EXPECT_EQ(0xbd, buffer[0]);
  }
}

TEST(fxcodec, DecodeDataReadBeyondBounds) {
  uint8_t buffer[16];
  {
    DecodeData dd(kStreamData);

    // Read beyond bounds in a single step.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(8u, opj_read_from_memory(buffer, sizeof(buffer) + 1, &dd));
    EXPECT_EQ(0x00, buffer[0]);
    EXPECT_EQ(0x01, buffer[1]);
    EXPECT_EQ(0x02, buffer[2]);
    EXPECT_EQ(0x03, buffer[3]);
    EXPECT_EQ(0x84, buffer[4]);
    EXPECT_EQ(0x85, buffer[5]);
    EXPECT_EQ(0x86, buffer[6]);
    EXPECT_EQ(0x87, buffer[7]);
    EXPECT_EQ(0xbd, buffer[8]);
  }
  {
    DecodeData dd(kStreamData);

    // Read well beyond bounds in a single step.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(8u, opj_read_from_memory(
                      buffer, std::numeric_limits<OPJ_SIZE_T>::max(), &dd));
    EXPECT_EQ(0x00, buffer[0]);
    EXPECT_EQ(0x01, buffer[1]);
    EXPECT_EQ(0x02, buffer[2]);
    EXPECT_EQ(0x03, buffer[3]);
    EXPECT_EQ(0x84, buffer[4]);
    EXPECT_EQ(0x85, buffer[5]);
    EXPECT_EQ(0x86, buffer[6]);
    EXPECT_EQ(0x87, buffer[7]);
    EXPECT_EQ(0xbd, buffer[8]);
  }
  {
    DecodeData dd(kStreamData);

    // Read of size 6 gets first 6 bytes.
    // rest of buffer intact.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(6u, opj_read_from_memory(buffer, 6, &dd));
    EXPECT_EQ(0x00, buffer[0]);
    EXPECT_EQ(0x01, buffer[1]);
    EXPECT_EQ(0x02, buffer[2]);
    EXPECT_EQ(0x03, buffer[3]);
    EXPECT_EQ(0x84, buffer[4]);
    EXPECT_EQ(0x85, buffer[5]);
    EXPECT_EQ(0xbd, buffer[6]);

    // Read of size 6 gets remaining two bytes.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(2u, opj_read_from_memory(buffer, 6, &dd));
    EXPECT_EQ(0x86, buffer[0]);
    EXPECT_EQ(0x87, buffer[1]);
    EXPECT_EQ(0xbd, buffer[2]);

    // Read of 6 more gets nothing and leaves rest of buffer intact.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 6, &dd));
    EXPECT_EQ(0xbd, buffer[0]);
  }
}

// Note: Some care needs to be taken here because the skip/seek functions
// take OPJ_OFF_T's as arguments, which are typically a signed type.
TEST(fxcodec, DecodeDataSkip) {
  uint8_t buffer[16];
  {
    DecodeData dd(kStreamData);

    // Skiping within buffer is allowed.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(1u, opj_skip_from_memory(1, &dd));
    EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0x01, buffer[0]);
    EXPECT_EQ(0xbd, buffer[1]);

    // Skiping 0 bytes changes nothing.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(0, opj_skip_from_memory(0, &dd));
    EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0x02, buffer[0]);
    EXPECT_EQ(0xbd, buffer[1]);

    // Skiping to EOS-1 is possible.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(4u, opj_skip_from_memory(4, &dd));
    EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0x87, buffer[0]);
    EXPECT_EQ(0xbd, buffer[1]);

    // Next read fails.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0xbd, buffer[0]);
  }
  {
    DecodeData dd(kStreamData);

    // Skiping directly to EOS is allowed.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(8u, opj_skip_from_memory(8, &dd));

    // Next read fails.
    EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0xbd, buffer[0]);
  }
  {
    DecodeData dd(kStreamData);

    // Skipping beyond end of stream is allowed and returns full distance.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(9u, opj_skip_from_memory(9, &dd));

    // Next read fails.
    EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0xbd, buffer[0]);
  }
  {
    DecodeData dd(kStreamData);

    // Skipping way beyond EOS is allowd, doesn't wrap, and returns
    // full distance.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(4u, opj_skip_from_memory(4, &dd));
    EXPECT_EQ(std::numeric_limits<OPJ_OFF_T>::max(),
              opj_skip_from_memory(std::numeric_limits<OPJ_OFF_T>::max(), &dd));

    // Next read fails. If it succeeds, it may mean we wrapped.
    EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0xbd, buffer[0]);
  }
  {
    DecodeData dd(kStreamData);

    // Negative skip within buffer not is allowed, position unchanged.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(4u, opj_skip_from_memory(4, &dd));
    EXPECT_EQ(kSkipError, opj_skip_from_memory(-2, &dd));

    // Next read succeeds as if nothing has happenned.
    EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0x84, buffer[0]);
    EXPECT_EQ(0xbd, buffer[1]);

    // Negative skip before buffer is not allowed, position unchanged.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(kSkipError, opj_skip_from_memory(-4, &dd));

    // Next read succeeds as if nothing has happenned.
    EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0x85, buffer[0]);
    EXPECT_EQ(0xbd, buffer[1]);
  }
  {
    DecodeData dd(kStreamData);

    // Negative skip way before buffer is not allowed, doesn't wrap
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(4u, opj_skip_from_memory(4, &dd));
    EXPECT_EQ(kSkipError,
              opj_skip_from_memory(std::numeric_limits<OPJ_OFF_T>::min(), &dd));

    // Next read succeeds. If it fails, it may mean we wrapped.
    EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0x84, buffer[0]);
    EXPECT_EQ(0xbd, buffer[1]);
  }
  {
    DecodeData dd(kStreamData);

    // Negative skip after EOS isn't alowed, still EOS.
    std::ranges::fill(buffer, 0xbd);
    EXPECT_EQ(8u, opj_skip_from_memory(8, &dd));
    EXPECT_EQ(kSkipError, opj_skip_from_memory(-4, &dd));

    // Next read fails.
    EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 1, &dd));
    EXPECT_EQ(0xbd, buffer[0]);
  }
}

TEST(fxcodec, DecodeDataSeek) {
  uint8_t buffer[16];
  DecodeData dd(kStreamData);

  // Seeking within buffer is allowed and read succeeds
  std::ranges::fill(buffer, 0xbd);
  EXPECT_TRUE(opj_seek_from_memory(1, &dd));
  EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
  EXPECT_EQ(0x01, buffer[0]);
  EXPECT_EQ(0xbd, buffer[1]);

  // Seeking before start returns error leaving position unchanged.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_FALSE(opj_seek_from_memory(-1, &dd));
  EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
  EXPECT_EQ(0x02, buffer[0]);
  EXPECT_EQ(0xbd, buffer[1]);

  // Seeking way before start returns error leaving position unchanged.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_FALSE(
      opj_seek_from_memory(std::numeric_limits<OPJ_OFF_T>::min(), &dd));
  EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
  EXPECT_EQ(0x03, buffer[0]);
  EXPECT_EQ(0xbd, buffer[1]);

  // Seeking exactly to EOS is allowed but read fails.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_TRUE(opj_seek_from_memory(8, &dd));
  EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 1, &dd));
  EXPECT_EQ(0xbd, buffer[0]);

  // Seeking back to zero offset is allowed and read succeeds.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_TRUE(opj_seek_from_memory(0, &dd));
  EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
  EXPECT_EQ(0x00, buffer[0]);
  EXPECT_EQ(0xbd, buffer[1]);

  // Seeking beyond end of stream is allowed but read fails.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_TRUE(opj_seek_from_memory(16, &dd));
  EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 1, &dd));
  EXPECT_EQ(0xbd, buffer[0]);

  // Seeking within buffer after seek past EOF restores good state.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_TRUE(opj_seek_from_memory(4, &dd));
  EXPECT_EQ(1u, opj_read_from_memory(buffer, 1, &dd));
  EXPECT_EQ(0x84, buffer[0]);
  EXPECT_EQ(0xbd, buffer[1]);

  // Seeking way beyond EOS is allowed, doesn't wrap, and read fails.
  std::ranges::fill(buffer, 0xbd);
  EXPECT_TRUE(opj_seek_from_memory(std::numeric_limits<OPJ_OFF_T>::max(), &dd));
  EXPECT_EQ(kReadError, opj_read_from_memory(buffer, 1, &dd));
  EXPECT_EQ(0xbd, buffer[0]);
}

TEST(fxcodec, YUV420ToRGB) {
  opj_image_comp_t u = {};  // Aggregate initialization.
  static_assert(std::is_aggregate_v<decltype(u)>);
  u.dx = 1;
  u.dy = 1;
  u.w = 16;
  u.h = 16;
  u.prec = 8;
  u.bpp = 8;
  opj_image_comp_t v = {};  // Aggregate initialization.
  static_assert(std::is_aggregate_v<decltype(v)>);
  v.dx = 1;
  v.dy = 1;
  v.w = 16;
  v.h = 16;
  v.prec = 8;
  v.bpp = 8;
  opj_image_comp_t y = {};  // Aggregate initialization.
  static_assert(std::is_aggregate_v<decltype(y)>);
  y.dx = 1;
  y.dy = 1;
  y.prec = 8;
  y.bpp = 8;
  opj_image_t img = {};  // Aggregate initialization.
  static_assert(std::is_aggregate_v<decltype(img)>);
  img.numcomps = 3;
  img.color_space = OPJ_CLRSPC_SYCC;
  img.comps = FX_Alloc(opj_image_comp_t, 3);
  const struct {
    OPJ_UINT32 w;
    bool expected;
  } cases[] = {{0, false}, {1, false},  {30, false}, {31, true},
               {32, true}, {33, false}, {34, false}, {UINT_MAX, false}};
  for (const auto& testcase : cases) {
    y.w = testcase.w;
    y.h = y.w;
    img.x1 = y.w;
    img.y1 = y.h;
    y.data = static_cast<OPJ_INT32*>(
        opj_image_data_alloc(y.w * y.h * sizeof(OPJ_INT32)));
    v.data = static_cast<OPJ_INT32*>(
        opj_image_data_alloc(v.w * v.h * sizeof(OPJ_INT32)));
    u.data = static_cast<OPJ_INT32*>(
        opj_image_data_alloc(u.w * u.h * sizeof(OPJ_INT32)));

    UNSAFE_TODO({
      FXSYS_memset(y.data, 1, y.w * y.h * sizeof(OPJ_INT32));
      FXSYS_memset(u.data, 0, u.w * u.h * sizeof(OPJ_INT32));
      FXSYS_memset(v.data, 0, v.w * v.h * sizeof(OPJ_INT32));
      img.comps[0] = y;
      img.comps[1] = u;
      img.comps[2] = v;
      CJPX_Decoder::Sycc420ToRgbForTesting(&img);
      if (testcase.expected) {
        EXPECT_EQ(img.comps[0].w, img.comps[1].w);
        EXPECT_EQ(img.comps[0].h, img.comps[1].h);
        EXPECT_EQ(img.comps[0].w, img.comps[2].w);
        EXPECT_EQ(img.comps[0].h, img.comps[2].h);
      } else {
        EXPECT_NE(img.comps[0].w, img.comps[1].w);
        EXPECT_NE(img.comps[0].h, img.comps[1].h);
        EXPECT_NE(img.comps[0].w, img.comps[2].w);
        EXPECT_NE(img.comps[0].h, img.comps[2].h);
      }
      opj_image_data_free(img.comps[0].data);
      opj_image_data_free(img.comps[1].data);
      opj_image_data_free(img.comps[2].data);
    });
  }
  FX_Free(img.comps);
}

TEST(fxcodec, YUV422ToRGB) {
  opj_image_comp_t u = {
      .dx = 2,
      .dy = 1,
      .w = 16,
      .h = 16,
      .prec = 8,
      .bpp = 8,
  };
  opj_image_comp_t v = {
      .dx = 2,
      .dy = 1,
      .w = 16,
      .h = 16,
      .prec = 8,
      .bpp = 8,
  };
  opj_image_comp_t y = {
      .dx = 1,
      .dy = 1,
      .w = 32,
      .h = 16,
      .prec = 8,
      .bpp = 8,
  };
  opj_image_t img = {
      .x1 = y.w,
      .y1 = y.h,
      .numcomps = 3,
      .color_space = OPJ_CLRSPC_SYCC,
      .comps = FX_Alloc(opj_image_comp_t, 3),
  };
  y.data = static_cast<OPJ_INT32*>(
      opj_image_data_alloc(y.w * y.h * sizeof(OPJ_INT32)));
  v.data = static_cast<OPJ_INT32*>(
      opj_image_data_alloc(v.w * v.h * sizeof(OPJ_INT32)));
  u.data = static_cast<OPJ_INT32*>(
      opj_image_data_alloc(u.w * u.h * sizeof(OPJ_INT32)));

  UNSAFE_TODO({
    FXSYS_memset(y.data, 1, y.w * y.h * sizeof(OPJ_INT32));
    FXSYS_memset(u.data, 0, u.w * u.h * sizeof(OPJ_INT32));
    FXSYS_memset(v.data, 0, v.w * v.h * sizeof(OPJ_INT32));
    img.comps[0] = y;
    img.comps[1] = u;
    img.comps[2] = v;
    CJPX_Decoder::Sycc422ToRgbForTesting(&img);
    EXPECT_EQ(32u, img.comps[0].w);
    EXPECT_EQ(16u, img.comps[0].h);
    EXPECT_EQ(32u, img.comps[1].w);
    EXPECT_EQ(16u, img.comps[1].h);
    EXPECT_EQ(32u, img.comps[2].w);
    EXPECT_EQ(16u, img.comps[2].h);
    opj_image_data_free(img.comps[0].data);
    opj_image_data_free(img.comps[1].data);
    opj_image_data_free(img.comps[2].data);
  });
  FX_Free(img.comps);
}

TEST(fxcodec, YUV444ToRGB) {
  opj_image_comp_t u = {
      .dx = 1,
      .dy = 1,
      .w = 16,
      .h = 16,
      .prec = 8,
      .bpp = 8,
  };
  opj_image_comp_t v = {
      .dx = 1,
      .dy = 1,
      .w = 16,
      .h = 16,
      .prec = 8,
      .bpp = 8,
  };
  opj_image_comp_t y = {
      .dx = 1,
      .dy = 1,
      .w = 16,
      .h = 16,
      .prec = 8,
      .bpp = 8,
  };
  opj_image_t img = {
      .x1 = y.w,
      .y1 = y.h,
      .numcomps = 3,
      .color_space = OPJ_CLRSPC_SYCC,
      .comps = FX_Alloc(opj_image_comp_t, 3),
  };
  y.data = static_cast<OPJ_INT32*>(
      opj_image_data_alloc(y.w * y.h * sizeof(OPJ_INT32)));
  v.data = static_cast<OPJ_INT32*>(
      opj_image_data_alloc(v.w * v.h * sizeof(OPJ_INT32)));
  u.data = static_cast<OPJ_INT32*>(
      opj_image_data_alloc(u.w * u.h * sizeof(OPJ_INT32)));

  UNSAFE_TODO({
    FXSYS_memset(y.data, 1, y.w * y.h * sizeof(OPJ_INT32));
    FXSYS_memset(u.data, 0, u.w * u.h * sizeof(OPJ_INT32));
    FXSYS_memset(v.data, 0, v.w * v.h * sizeof(OPJ_INT32));
    img.comps[0] = y;
    img.comps[1] = u;
    img.comps[2] = v;
    CJPX_Decoder::Sycc444ToRgbForTesting(&img);
    EXPECT_EQ(16u, img.comps[0].w);
    EXPECT_EQ(16u, img.comps[0].h);
    EXPECT_EQ(16u, img.comps[1].w);
    EXPECT_EQ(16u, img.comps[1].h);
    EXPECT_EQ(16u, img.comps[2].w);
    EXPECT_EQ(16u, img.comps[2].h);
    opj_image_data_free(img.comps[0].data);
    opj_image_data_free(img.comps[1].data);
    opj_image_data_free(img.comps[2].data);
  });
  FX_Free(img.comps);
}

TEST(fxcodec, ColorSyccToRGB) {
  opj_image_t img = {
      .numcomps = 2,
      .color_space = OPJ_CLRSPC_SYCC,
      .comps = FX_Alloc(opj_image_comp_t, 2),
  };
  CJPX_Decoder::ColorSyccToRgbForTesting(&img);
  EXPECT_EQ(OPJ_CLRSPC_GRAY, img.color_space);
  FX_Free(img.comps);

  opj_image_comp_t u = {
      .dx = 1,
      .dy = 1,
      .w = 16,
      .h = 16,
      .prec = 8,
      .bpp = 8,
  };
  opj_image_comp_t v = {
      .dx = 1,
      .dy = 1,
      .w = 16,
      .h = 16,
      .prec = 8,
      .bpp = 8,
  };
  opj_image_comp_t y = {
      .dx = 1,
      .dy = 1,
      .w = 16,
      .h = 16,
      .prec = 8,
      .bpp = 8,
  };

  img = {
      .numcomps = 3,
      .color_space = OPJ_CLRSPC_SYCC,
      .comps = FX_Alloc(opj_image_comp_t, 3),
  };
  y.data = static_cast<OPJ_INT32*>(
      opj_image_data_alloc(y.w * y.h * sizeof(OPJ_INT32)));
  v.data = static_cast<OPJ_INT32*>(
      opj_image_data_alloc(v.w * v.h * sizeof(OPJ_INT32)));
  u.data = static_cast<OPJ_INT32*>(
      opj_image_data_alloc(u.w * u.h * sizeof(OPJ_INT32)));

  UNSAFE_TODO({
    FXSYS_memset(y.data, 1, y.w * y.h * sizeof(OPJ_INT32));
    FXSYS_memset(u.data, 0, u.w * u.h * sizeof(OPJ_INT32));
    FXSYS_memset(v.data, 0, v.w * v.h * sizeof(OPJ_INT32));
    img.comps[0] = y;
    img.comps[1] = u;
    img.comps[2] = v;
    CJPX_Decoder::ColorSyccToRgbForTesting(&img);
    EXPECT_EQ(OPJ_CLRSPC_SRGB, img.color_space);
    opj_image_data_free(img.comps[0].data);
    opj_image_data_free(img.comps[1].data);
    opj_image_data_free(img.comps[2].data);
  });
  FX_Free(img.comps);
}

#if !defined(USE_SYSTEM_LIBOPENJPEG2)
namespace {

struct OpjThreadPoolDeleter {
  void operator()(opj_thread_pool_t* ptr) const {
    opj_thread_pool_destroy(ptr);
  }
};

using ScopedOpjThreadPool =
    std::unique_ptr<opj_thread_pool_t, OpjThreadPoolDeleter>;

ScopedOpjThreadPool CreateOpjThreadPool() {
  return ScopedOpjThreadPool(opj_thread_pool_create(0));
}

}  // namespace

TEST(fxcodec, DwtDecode53VerticalSimdMatchesScalar) {
  ScopedOpjThreadPool thread_pool = CreateOpjThreadPool();
  ASSERT_TRUE(thread_pool);

  // 35 columns exercises SSE2/NEON (8), AVX2 (16), and AVX512F (32) SIMD
  // batches plus the scalar column tail.
  constexpr OPJ_UINT32 kTileCols = 35;
  constexpr OPJ_INT32 kLowPassCols =
      static_cast<OPJ_INT32>((kTileCols + 1) / 2);
  for (OPJ_INT32 y0 : {0, 1}) {
    for (OPJ_INT32 len = 1; len <= 9; ++len) {
      const OPJ_INT32 y1 = y0 + len;
      const OPJ_INT32 res0_y0 = (y0 + 1) >> 1;
      const OPJ_INT32 res0_y1 = (y1 + 1) >> 1;

      // With constant low-pass rows and zero high-pass rows, every column of
      // the multi-column tile must match the single-column scalar transform.
      std::vector<OPJ_INT32> scalar_data(static_cast<size_t>(len));
      std::vector<OPJ_INT32> simd_data(static_cast<size_t>(len) * kTileCols, 0);
      for (OPJ_INT32 r = 0; r < len; ++r) {
        const OPJ_INT32 sample = (r * 17 + 5) * ((r & 1) ? -1 : 1);
        scalar_data[static_cast<size_t>(r)] = sample;
        for (OPJ_INT32 c = 0; c < kLowPassCols; ++c) {
          simd_data[static_cast<size_t>(r) * kTileCols +
                    static_cast<size_t>(c)] = sample;
        }
      }

      std::array<opj_tcd_resolution_t, 2> scalar_res = {};
      scalar_res[0].x0 = 0;
      scalar_res[0].y0 = res0_y0;
      scalar_res[0].x1 = 1;
      scalar_res[0].y1 = res0_y1;
      scalar_res[1].x0 = 0;
      scalar_res[1].y0 = y0;
      scalar_res[1].x1 = 1;
      scalar_res[1].y1 = y1;

      opj_tcd_tilecomp_t scalar_tilec = {};
      scalar_tilec.resolutions = scalar_res.data();
      scalar_tilec.minimum_num_resolutions = 2;
      scalar_tilec.data = scalar_data.data();

      opj_tcd_t tcd = {};
      tcd.thread_pool = thread_pool.get();
      tcd.whole_tile_decoding = OPJ_TRUE;
      ASSERT_TRUE(opj_dwt_decode(&tcd, &scalar_tilec, 2));

      std::array<opj_tcd_resolution_t, 2> simd_res = {};
      simd_res[0].x0 = 0;
      simd_res[0].y0 = res0_y0;
      simd_res[0].x1 = kLowPassCols;
      simd_res[0].y1 = res0_y1;
      simd_res[1].x0 = 0;
      simd_res[1].y0 = y0;
      simd_res[1].x1 = static_cast<OPJ_INT32>(kTileCols);
      simd_res[1].y1 = y1;

      opj_tcd_tilecomp_t simd_tilec = {};
      simd_tilec.resolutions = simd_res.data();
      simd_tilec.minimum_num_resolutions = 2;
      simd_tilec.data = simd_data.data();

      ASSERT_TRUE(opj_dwt_decode(&tcd, &simd_tilec, 2))
          << "y0=" << y0 << " len=" << len;

      for (OPJ_INT32 r = 0; r < len; ++r) {
        for (OPJ_UINT32 c = 0; c < kTileCols; ++c) {
          EXPECT_EQ(scalar_data[static_cast<size_t>(r)],
                    simd_data[static_cast<size_t>(r) * kTileCols + c])
              << "Mismatch at y0=" << y0 << " len=" << len << " r=" << r
              << " c=" << c;
        }
      }
    }
  }
}

TEST(fxcodec, DwtDecode97MatchesSeparable1D) {
  ScopedOpjThreadPool thread_pool = CreateOpjThreadPool();
  ASSERT_TRUE(thread_pool);

  // Width 15 (kLowCols = 8, 32 bytes) with 16-byte aligned storage keeps both
  // k = 0 and k = 1 passes on opj_v8dwt_interleave_h's fast path for rows 0-7.
  // Height 11 covers that 8-row fast batch plus a 3-row slow tail (rows 8-10),
  // and width 15 covers one 8-column vertical batch plus a 7-column tail.
  constexpr OPJ_INT32 kWidth = 15;
  constexpr OPJ_INT32 kHeight = 11;
  constexpr OPJ_INT32 kLowCols = (kWidth + 1) >> 1;
  static_assert((kLowCols * sizeof(float)) % 16 == 0);
  constexpr size_t kCount = static_cast<size_t>(kWidth) * kHeight;

  opj_tcd_t tcd = {};
  tcd.thread_pool = thread_pool.get();
  tcd.whole_tile_decoding = OPJ_TRUE;

  for (OPJ_INT32 y0 : {0, 1}) {
    const OPJ_INT32 y1 = y0 + kHeight;
    const OPJ_INT32 res0_y0 = (y0 + 1) >> 1;
    const OPJ_INT32 res0_y1 = (y1 + 1) >> 1;

    alignas(16) std::array<float, kCount> tile = {};
    for (OPJ_INT32 r = 0; r < kHeight; ++r) {
      for (OPJ_INT32 c = 0; c < kWidth; ++c) {
        const int sign = ((r + c) & 1) ? -1 : 1;
        tile[static_cast<size_t>(r) * kWidth + static_cast<size_t>(c)] =
            static_cast<float>((r * 13 + c * 7 + 3) * sign);
      }
    }
    std::array<float, kCount> expected = tile;

    // Reference: 1-row horizontal 9/7 per row (vertical pass is a no-op for
    // height 1 with cas == 0), then 1-column vertical 9/7 per column.
    for (OPJ_INT32 r = 0; r < kHeight; ++r) {
      std::array<float, kWidth> row = {};
      for (OPJ_INT32 c = 0; c < kWidth; ++c) {
        row[static_cast<size_t>(c)] =
            expected[static_cast<size_t>(r) * kWidth + static_cast<size_t>(c)];
      }
      std::array<opj_tcd_resolution_t, 2> h_res = {};
      h_res[0].x1 = kLowCols;
      h_res[0].y1 = 1;
      h_res[1].x1 = kWidth;
      h_res[1].y1 = 1;
      opj_tcd_tilecomp_t h_tilec = {};
      h_tilec.resolutions = h_res.data();
      h_tilec.minimum_num_resolutions = 2;
      h_tilec.data = reinterpret_cast<OPJ_INT32*>(row.data());
      ASSERT_TRUE(opj_dwt_decode_real(&tcd, &h_tilec, 2))
          << "y0=" << y0 << " r=" << r;
      for (OPJ_INT32 c = 0; c < kWidth; ++c) {
        expected[static_cast<size_t>(r) * kWidth + static_cast<size_t>(c)] =
            row[static_cast<size_t>(c)];
      }
    }
    for (OPJ_INT32 c = 0; c < kWidth; ++c) {
      std::array<float, kHeight> col = {};
      for (OPJ_INT32 r = 0; r < kHeight; ++r) {
        col[static_cast<size_t>(r)] =
            expected[static_cast<size_t>(r) * kWidth + static_cast<size_t>(c)];
      }
      std::array<opj_tcd_resolution_t, 2> v_res = {};
      v_res[0].y0 = res0_y0;
      v_res[0].x1 = 1;
      v_res[0].y1 = res0_y1;
      v_res[1].y0 = y0;
      v_res[1].x1 = 1;
      v_res[1].y1 = y1;
      opj_tcd_tilecomp_t v_tilec = {};
      v_tilec.resolutions = v_res.data();
      v_tilec.minimum_num_resolutions = 2;
      v_tilec.data = reinterpret_cast<OPJ_INT32*>(col.data());
      ASSERT_TRUE(opj_dwt_decode_real(&tcd, &v_tilec, 2))
          << "y0=" << y0 << " c=" << c;
      for (OPJ_INT32 r = 0; r < kHeight; ++r) {
        expected[static_cast<size_t>(r) * kWidth + static_cast<size_t>(c)] =
            col[static_cast<size_t>(r)];
      }
    }

    std::array<opj_tcd_resolution_t, 2> res = {};
    res[0].y0 = res0_y0;
    res[0].x1 = kLowCols;
    res[0].y1 = res0_y1;
    res[1].y0 = y0;
    res[1].x1 = kWidth;
    res[1].y1 = y1;

    opj_tcd_tilecomp_t tilec = {};
    tilec.resolutions = res.data();
    tilec.minimum_num_resolutions = 2;
    tilec.data = reinterpret_cast<OPJ_INT32*>(tile.data());

    ASSERT_TRUE(opj_dwt_decode_real(&tcd, &tilec, 2)) << "y0=" << y0;

    for (OPJ_INT32 r = 0; r < kHeight; ++r) {
      for (OPJ_INT32 c = 0; c < kWidth; ++c) {
        const size_t idx =
            static_cast<size_t>(r) * kWidth + static_cast<size_t>(c);
        EXPECT_NEAR(expected[idx], tile[idx], 1e-4f)
            << "y0=" << y0 << " r=" << r << " c=" << c;
      }
    }
  }
}
#endif  // !defined(USE_SYSTEM_LIBOPENJPEG2)

TEST(fxcodec, CJPXDecoderDwt53And97RoundTrip) {
  auto build_j2k = [](uint32_t width, uint32_t height, uint32_t y0,
                      uint8_t wavelet_type) {
    std::vector<uint8_t> bytes;
    auto push_u8 = [&bytes](uint32_t v) {
      bytes.push_back(static_cast<uint8_t>(v & 0xff));
    };
    auto push_u16 = [&push_u8](uint32_t v) {
      push_u8(v >> 8);
      push_u8(v);
    };
    auto push_u32 = [&push_u16](uint32_t v) {
      push_u16(v >> 16);
      push_u16(v & 0xffff);
    };

    const uint32_t xsiz = width;
    const uint32_t ysiz = y0 + height;
    push_u16(0xff4f);  // SOC
    push_u16(0xff51);  // SIZ
    push_u16(41);      // Lsiz
    push_u16(0);       // Rsiz
    push_u32(xsiz);
    push_u32(ysiz);
    push_u32(0);
    push_u32(y0);
    push_u32(xsiz);
    push_u32(ysiz);
    push_u32(0);
    push_u32(0);
    push_u16(1);  // Csiz = 1 component
    push_u8(7);   // Ssiz = 8-bit unsigned
    push_u8(1);   // XRsiz
    push_u8(1);   // YRsiz
    push_u16(0xff52);  // COD
    push_u16(12);      // Lcod
    push_u8(0);        // Scod
    push_u8(0);        // SGcod: LRCP progression
    push_u16(1);       // SGcod: 1 layer
    push_u8(0);        // SGcod: no MCT
    push_u8(1);        // SPcod: 1 decomposition level
    push_u8(0);        // SPcod: cblk width 4
    push_u8(8);        // SPcod: cblk height 1024
    push_u8(0);        // SPcod: cblk style
    push_u8(wavelet_type);
    push_u16(0xff5c);  // QCD
    if (wavelet_type == 1) {
      push_u16(7);     // Lqcd
      push_u8(0x40);   // Sqcd: no quantization (5-3 reversible)
      for (int i = 0; i < 4; ++i) {
        push_u8(8 << 3);
      }
    } else {
      push_u16(11);    // Lqcd
      push_u8(0x42);   // Sqcd: scalar expounded (9-7 irreversible)
      for (int i = 0; i < 4; ++i) {
        push_u16(8 << 11);
      }
    }
    constexpr uint32_t kNumPackets = 2;
    push_u16(0xff90);  // SOT
    push_u16(10);      // Lsot
    push_u16(0);       // Isot
    push_u32(14 + kNumPackets);
    push_u8(0);        // TPsot
    push_u8(1);        // TNsot
    push_u16(0xff93);  // SOD
    for (uint32_t i = 0; i < kNumPackets; ++i) {
      push_u8(0);  // Empty packet
    }
    push_u16(0xffd9);  // EOC
    return bytes;
  };

  for (uint8_t wavelet : {uint8_t{0}, uint8_t{1}}) {
    for (uint32_t width : {8u, 11u, 16u}) {
      for (uint32_t y0 : {0u, 1u}) {
        for (uint32_t height : {4u, 5u, 9u}) {
          std::vector<uint8_t> j2k = build_j2k(width, height, y0, wavelet);
          std::unique_ptr<CJPX_Decoder> decoder = CJPX_Decoder::Create(
              j2k, CJPX_Decoder::ColorSpaceOption::kNone,
              /*resolution_levels_to_skip=*/0, /*strict_mode=*/true);
          ASSERT_TRUE(decoder);
          ASSERT_TRUE(decoder->StartDecode());
          CJPX_Decoder::JpxImageInfo info = decoder->GetInfo();
          EXPECT_EQ(width, info.width);
          EXPECT_EQ(height, info.height);
          EXPECT_EQ(1u, info.channels);

          const uint32_t pitch = (width + 3u) & ~3u;
          std::vector<uint8_t> output(pitch * height, 0);
          ASSERT_TRUE(decoder->Decode(output, pitch, /*swap_rgb=*/false, 1));
          for (uint32_t r = 0; r < height; ++r) {
            for (uint32_t c = 0; c < width; ++c) {
              EXPECT_EQ(128u, output[r * pitch + c]);
            }
          }
        }
      }
    }
  }
}

}  // namespace fxcodec
