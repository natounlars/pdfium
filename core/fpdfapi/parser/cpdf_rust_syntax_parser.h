// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FPDFAPI_PARSER_CPDF_RUST_SYNTAX_PARSER_H_
#define CORE_FPDFAPI_PARSER_CPDF_RUST_SYNTAX_PARSER_H_

#include <stdint.h>

#include <memory>

#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/fx_types.h"
#include "core/fxcrt/span.h"

// Forward declare internal implementation struct to keep CXX symbols private.
class CPDF_RustSyntaxParser {
 public:
  struct WordResult {
    ByteString word;
    bool is_number;
  };

  CPDF_RustSyntaxParser(pdfium::span<const uint8_t> data,
                        FX_FILESIZE header_offset);
  ~CPDF_RustSyntaxParser();

  FX_FILESIZE GetPos() const;
  void SetPos(FX_FILESIZE pos);
  FX_FILESIZE GetDocumentSize() const;

  bool GetNextChar(uint8_t& ch);
  bool GetCharAt(FX_FILESIZE pos, uint8_t& ch);
  void ToNextLine();
  void ToNextWord();

  WordResult GetNextWord();
  ByteString PeekNextWord();
  ByteString GetKeyword();

  ByteString ReadString();
  DataVector<uint8_t> ReadHexString();
  uint32_t GetDirectNum();

  bool ParseIndirectObjectHeader(uint32_t& obj_num, uint32_t& gen_num);
  FX_FILESIZE FindTag(ByteStringView tag);
  bool BackwardsSearchToWord(ByteStringView word, FX_FILESIZE limit);

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

#endif  // CORE_FPDFAPI_PARSER_CPDF_RUST_SYNTAX_PARSER_H_
