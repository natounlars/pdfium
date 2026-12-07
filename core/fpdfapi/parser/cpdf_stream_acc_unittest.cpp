// Copyright 2018 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/cpdf_stream_acc.h"

#include <stdint.h>

#include <algorithm>
#include <array>
#include <utility>

#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_name.h"
#include "core/fpdfapi/parser/cpdf_stream.h"
#include "core/fxcodec/flate/flatemodule.h"
#include "core/fxcrt/cfx_memorystream.h"
#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/fx_stream.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/invalid_seekable_read_stream.h"

TEST(StreamAccTest, ReadRawDataFailed) {
  auto stream = pdfium::MakeRetain<CPDF_Stream>(
      pdfium::MakeRetain<InvalidSeekableReadStream>(1024),
      pdfium::MakeRetain<CPDF_Dictionary>());
  auto stream_acc = pdfium::MakeRetain<CPDF_StreamAcc>(std::move(stream));
  stream_acc->LoadAllDataRaw();
  EXPECT_TRUE(stream_acc->GetSpan().empty());
}

// Regression test for crbug.com/1361849. Should not trigger dangling pointer
// failure with UnownedPtr.
TEST(StreamAccTest, DataStreamLifeTime) {
  static constexpr uint8_t kData[] = {'a', 'b', 'c'};
  auto stream = pdfium::MakeRetain<CPDF_Stream>(kData);
  auto stream_acc = pdfium::MakeRetain<CPDF_StreamAcc>(stream);
  stream_acc->LoadAllDataRaw();
  stream.Reset();
  auto span = stream_acc->GetSpan();
  EXPECT_TRUE(
      std::equal(std::begin(kData), std::end(kData), span.begin(), span.end()));
}

TEST(StreamAccTest, MemoryStreamMutationPreservesLoadedData) {
  static constexpr auto kInitial = std::to_array<uint8_t>({'a', 'b', 'c', 'd'});
  static constexpr auto kTakeReplacement = std::to_array<uint8_t>({'x', 'y'});
  static constexpr auto kSetReplacement =
      std::to_array<uint8_t>({'1', '2', '3'});

  auto stream = pdfium::MakeRetain<CPDF_Stream>(kInitial);
  auto stream_acc = pdfium::MakeRetain<CPDF_StreamAcc>(stream);
  stream_acc->LoadAllDataRaw();

  stream->TakeData(
      DataVector<uint8_t>(kTakeReplacement.begin(), kTakeReplacement.end()));
  EXPECT_THAT(stream_acc->GetSpan(), testing::ElementsAre('a', 'b', 'c', 'd'));

  stream->SetData(kSetReplacement);
  EXPECT_THAT(stream_acc->GetSpan(), testing::ElementsAre('a', 'b', 'c', 'd'));
}

TEST(StreamAccTest, ImageAccFlateDataSurvivesStreamMutation) {
  static constexpr auto kImagePayload =
      std::to_array<uint8_t>({'i', 'm', 'g', '_', 'd', 'a', 't', 'a'});
  DataVector<uint8_t> encoded = FlateModule::Encode(kImagePayload);
  ASSERT_FALSE(encoded.empty());
  const DataVector<uint8_t> expected_encoded = encoded;

  auto dict = pdfium::MakeRetain<CPDF_Dictionary>();
  dict->SetNewFor<CPDF_Name>("Subtype", "Image");
  dict->SetNewFor<CPDF_Name>("Filter", "FlateDecode");
  auto stream =
      pdfium::MakeRetain<CPDF_Stream>(std::move(encoded), std::move(dict));

  auto stream_acc = pdfium::MakeRetain<CPDF_StreamAcc>(stream);
  stream_acc->LoadAllDataImageAcc(0);
  EXPECT_EQ("FlateDecode", stream_acc->GetImageDecoder());
  ASSERT_EQ(expected_encoded, DataVector<uint8_t>(stream_acc->GetSpan().begin(),
                                                  stream_acc->GetSpan().end()));

  static constexpr auto kReplacement = std::to_array<uint8_t>({'n', 'e', 'w'});
  stream->SetDataAndRemoveFilter(kReplacement);
  EXPECT_EQ("FlateDecode", stream_acc->GetImageDecoder());
  EXPECT_EQ(expected_encoded, DataVector<uint8_t>(stream_acc->GetSpan().begin(),
                                                  stream_acc->GetSpan().end()));
}

TEST(StreamAccTest, FilteredDataSurvivesStreamMutation) {
  static constexpr auto kPlaintext =
      std::to_array<uint8_t>({'h', 'e', 'l', 'l', 'o'});
  DataVector<uint8_t> encoded = FlateModule::Encode(kPlaintext);
  ASSERT_FALSE(encoded.empty());

  auto dict = pdfium::MakeRetain<CPDF_Dictionary>();
  dict->SetNewFor<CPDF_Name>("Filter", "FlateDecode");
  auto stream =
      pdfium::MakeRetain<CPDF_Stream>(std::move(encoded), std::move(dict));

  auto stream_acc = pdfium::MakeRetain<CPDF_StreamAcc>(stream);
  stream_acc->LoadAllDataFiltered();
  ASSERT_THAT(stream_acc->GetSpan(),
              testing::ElementsAre('h', 'e', 'l', 'l', 'o'));

  stream->TakeData({'z'});
  EXPECT_THAT(stream_acc->GetSpan(),
              testing::ElementsAre('h', 'e', 'l', 'l', 'o'));
}

TEST(StreamAccTest, MemoryStreamFileSnapshotAndEmptyRead) {
  auto mem_stream = pdfium::MakeRetain<CFX_MemoryStream>();
  static constexpr auto kInitial = std::to_array<uint8_t>({'a', 'b', 'c'});
  static constexpr auto kAppend = std::to_array<uint8_t>({'x', 'y'});
  ASSERT_TRUE(mem_stream->WriteBlock(kInitial));

  auto stream = pdfium::MakeRetain<CPDF_Stream>(
      mem_stream, pdfium::MakeRetain<CPDF_Dictionary>());
  auto stream_acc = pdfium::MakeRetain<CPDF_StreamAcc>(stream);
  stream_acc->LoadAllDataRaw();

  // Mutating the non-span backing stream must not affect `stream_acc`.
  ASSERT_TRUE(mem_stream->WriteBlock(kAppend));
  EXPECT_THAT(stream_acc->GetSpan(), testing::ElementsAre('a', 'b', 'c'));

  auto empty_file_stream = pdfium::MakeRetain<CPDF_Stream>(
      pdfium::MakeRetain<InvalidSeekableReadStream>(0),
      pdfium::MakeRetain<CPDF_Dictionary>());
  auto empty_acc = pdfium::MakeRetain<CPDF_StreamAcc>(empty_file_stream);
  empty_acc->LoadAllDataRaw();
  EXPECT_TRUE(empty_acc->GetSpan().empty());
}
