// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxcodec/icc/icc_transform.h"

#include <stdint.h>

#include <array>
#include <memory>

#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/span.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace fxcodec {

namespace {

DataVector<uint8_t> SerializeProfile(cmsHPROFILE profile) {
  cmsUInt32Number bytes_needed = 0;
  if (!cmsSaveProfileToMem(profile, nullptr, &bytes_needed) ||
      bytes_needed == 0) {
    return {};
  }
  DataVector<uint8_t> buffer(bytes_needed);
  if (!cmsSaveProfileToMem(profile, buffer.data(), &bytes_needed)) {
    return {};
  }
  return buffer;
}

}  // namespace

TEST(IccTransformTest, IsValidIccComponents) {
  EXPECT_TRUE(IccTransform::IsValidIccComponents(1));
  EXPECT_TRUE(IccTransform::IsValidIccComponents(3));
  EXPECT_TRUE(IccTransform::IsValidIccComponents(4));

  EXPECT_FALSE(IccTransform::IsValidIccComponents(-1));
  EXPECT_FALSE(IccTransform::IsValidIccComponents(0));
  EXPECT_FALSE(IccTransform::IsValidIccComponents(2));
  EXPECT_FALSE(IccTransform::IsValidIccComponents(5));
  EXPECT_FALSE(IccTransform::IsValidIccComponents(16));
}

TEST(IccTransformTest, InvalidProfiles) {
  EXPECT_FALSE(IccTransform::CreateTransformSRGB({}));

  static constexpr uint8_t kGarbage[] = {0x00, 0x01, 0x02, 0x03, 0x04};
  EXPECT_FALSE(IccTransform::CreateTransformSRGB(kGarbage));
}

TEST(IccTransformTest, SRGBProfile) {
  cmsHPROFILE profile = cmsCreate_sRGBProfile();
  ASSERT_TRUE(profile);
  DataVector<uint8_t> profile_data = SerializeProfile(profile);
  cmsCloseProfile(profile);
  ASSERT_FALSE(profile_data.empty());

  std::unique_ptr<IccTransform> transform =
      IccTransform::CreateTransformSRGB(profile_data);
  ASSERT_TRUE(transform);

  // Translate single pixel float components.
  static constexpr float kSrcRgb[3] = {1.0f, 0.0f, 0.0f};
  float dst_rgb[3] = {0.0f, 0.0f, 0.0f};
  transform->Translate(kSrcRgb, dst_rgb);
  EXPECT_NEAR(dst_rgb[0], 1.0f, 0.05f);
  EXPECT_NEAR(dst_rgb[1], 0.0f, 0.05f);
  EXPECT_NEAR(dst_rgb[2], 0.0f, 0.05f);

  // Translate scanline with 8-bit samples.
  // Note that destination is BGR_8 format per cmsCreateTransform.
  static constexpr uint8_t kSrcPixel[3] = {255, 0, 0};
  uint8_t dst_pixel[3] = {0, 0, 0};
  transform->TranslateScanline(dst_pixel, kSrcPixel, 1);
  EXPECT_EQ(dst_pixel[0], 0);    // B
  EXPECT_EQ(dst_pixel[1], 0);    // G
  EXPECT_EQ(dst_pixel[2], 255);  // R
}

TEST(IccTransformTest, LabProfile) {
  cmsHPROFILE profile = cmsCreateLab4Profile(nullptr);
  ASSERT_TRUE(profile);
  DataVector<uint8_t> profile_data = SerializeProfile(profile);
  cmsCloseProfile(profile);
  ASSERT_FALSE(profile_data.empty());

  std::unique_ptr<IccTransform> transform =
      IccTransform::CreateTransformSRGB(profile_data);
  ASSERT_TRUE(transform);

  // L*=100, a*=0, b*=0 is diffuse white.
  static constexpr float kLabWhite[3] = {100.0f, 0.0f, 0.0f};
  float dst_rgb[3] = {0.0f, 0.0f, 0.0f};
  transform->Translate(kLabWhite, dst_rgb);
  EXPECT_NEAR(dst_rgb[0], 1.0f, 0.05f);
  EXPECT_NEAR(dst_rgb[1], 1.0f, 0.05f);
  EXPECT_NEAR(dst_rgb[2], 1.0f, 0.05f);

  // Translate scanline with 8-bit Lab samples.
  // 1 pixel = 3 bytes (L=255, a=128, b=128 is diffuse white).
  // Note that destination is BGR_8 format per cmsCreateTransform.
  static constexpr uint8_t kLabWhitePixel[3] = {255, 128, 128};
  uint8_t dst_pixel[3] = {0, 0, 0};
  transform->TranslateScanline(dst_pixel, kLabWhitePixel, 1);
  EXPECT_NEAR(dst_pixel[0], 255, 5);  // B
  EXPECT_NEAR(dst_pixel[1], 255, 5);  // G
  EXPECT_NEAR(dst_pixel[2], 255, 5);  // R

  // 0 pixels is a no-op.
  transform->TranslateScanline({}, {}, 0);

  // Translate scanline with multiple 8-bit Lab samples (2 pixels).
  static constexpr uint8_t kLabTwoPixels[6] = {255, 128, 128, 255, 128, 128};
  uint8_t dst_two_pixels[6] = {};
  transform->TranslateScanline(dst_two_pixels, kLabTwoPixels, 2);
  EXPECT_NEAR(dst_two_pixels[0], 255, 5);  // B0
  EXPECT_NEAR(dst_two_pixels[1], 255, 5);  // G0
  EXPECT_NEAR(dst_two_pixels[2], 255, 5);  // R0
  EXPECT_NEAR(dst_two_pixels[3], 255, 5);  // B1
  EXPECT_NEAR(dst_two_pixels[4], 255, 5);  // G1
  EXPECT_NEAR(dst_two_pixels[5], 255, 5);  // R1
}

TEST(IccTransformTest, GrayProfile) {
  cmsToneCurve* gamma = cmsBuildGamma(nullptr, 2.2);
  ASSERT_TRUE(gamma);
  cmsHPROFILE profile = cmsCreateGrayProfile(nullptr, gamma);
  cmsFreeToneCurve(gamma);
  ASSERT_TRUE(profile);
  DataVector<uint8_t> profile_data = SerializeProfile(profile);
  cmsCloseProfile(profile);
  ASSERT_FALSE(profile_data.empty());

  std::unique_ptr<IccTransform> transform =
      IccTransform::CreateTransformSRGB(profile_data);
  ASSERT_TRUE(transform);

  static constexpr float kGrayWhite[1] = {1.0f};
  float dst_rgb[3] = {0.0f, 0.0f, 0.0f};
  transform->Translate(kGrayWhite, dst_rgb);
  EXPECT_NEAR(dst_rgb[0], 1.0f, 0.05f);
  EXPECT_NEAR(dst_rgb[1], 1.0f, 0.05f);
  EXPECT_NEAR(dst_rgb[2], 1.0f, 0.05f);
}

}  // namespace fxcodec
