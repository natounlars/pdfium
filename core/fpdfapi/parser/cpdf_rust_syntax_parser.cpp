// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/cpdf_rust_syntax_parser.h"

#include <stdint.h>

#include <memory>
#include <utility>

#include "core/fpdfapi/parser/cpdf_syntax_parser_ffi.rs.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/fx_types.h"
#include "core/fxcrt/span.h"

namespace {

ByteString ByteStringFromRustVec(const rust::Vec<uint8_t>& vec) {
  if (vec.empty()) {
    return ByteString();
  }
  return ByteString(
      ByteStringView(UNSAFE_BUFFERS(pdfium::span(vec.data(), vec.size()))));
}

ByteString ByteStringFromRustString(const rust::String& str) {
  if (str.empty()) {
    return ByteString();
  }
  return ByteString(ByteStringView(UNSAFE_BUFFERS(
      pdfium::span(reinterpret_cast<const uint8_t*>(str.data()), str.size()))));
}

}  // namespace

struct CPDF_RustSyntaxParser::Impl {
  explicit Impl(pdfium::span<const uint8_t> data, FX_FILESIZE header_offset)
      : parser(pfx_rust::syntax_parser::create_syntax_parser(
            rust::Slice<const uint8_t>(data),
            header_offset)) {}

  rust::Box<pfx_rust::syntax_parser::RustSyntaxParser> parser;
};

CPDF_RustSyntaxParser::CPDF_RustSyntaxParser(pdfium::span<const uint8_t> data,
                                             FX_FILESIZE header_offset)
    : impl_(std::make_unique<Impl>(data, header_offset)) {}

CPDF_RustSyntaxParser::~CPDF_RustSyntaxParser() = default;

FX_FILESIZE CPDF_RustSyntaxParser::GetPos() const {
  return pfx_rust::syntax_parser::get_pos(*impl_->parser);
}

void CPDF_RustSyntaxParser::SetPos(FX_FILESIZE pos) {
  pfx_rust::syntax_parser::set_pos(*impl_->parser, pos);
}

FX_FILESIZE CPDF_RustSyntaxParser::GetDocumentSize() const {
  return pfx_rust::syntax_parser::get_document_size(*impl_->parser);
}

bool CPDF_RustSyntaxParser::GetNextChar(uint8_t& ch) {
  return pfx_rust::syntax_parser::get_next_char(*impl_->parser, ch);
}

bool CPDF_RustSyntaxParser::GetCharAt(FX_FILESIZE pos, uint8_t& ch) {
  return pfx_rust::syntax_parser::get_char_at(*impl_->parser, pos, ch);
}

void CPDF_RustSyntaxParser::ToNextLine() {
  pfx_rust::syntax_parser::to_next_line(*impl_->parser);
}

void CPDF_RustSyntaxParser::ToNextWord() {
  pfx_rust::syntax_parser::to_next_word(*impl_->parser);
}

CPDF_RustSyntaxParser::WordResult CPDF_RustSyntaxParser::GetNextWord() {
  pfx_rust::syntax_parser::WordResult wr =
      pfx_rust::syntax_parser::get_next_word(*impl_->parser);
  return {ByteStringFromRustVec(wr.word), wr.is_number};
}

ByteString CPDF_RustSyntaxParser::PeekNextWord() {
  pfx_rust::syntax_parser::WordResult wr =
      pfx_rust::syntax_parser::peek_next_word(*impl_->parser);
  return ByteStringFromRustVec(wr.word);
}

ByteString CPDF_RustSyntaxParser::GetKeyword() {
  rust::String kw = pfx_rust::syntax_parser::get_keyword(*impl_->parser);
  return ByteStringFromRustString(kw);
}

ByteString CPDF_RustSyntaxParser::ReadString() {
  rust::Vec<uint8_t> vec = pfx_rust::syntax_parser::read_string(*impl_->parser);
  return ByteStringFromRustVec(vec);
}

DataVector<uint8_t> CPDF_RustSyntaxParser::ReadHexString() {
  rust::Vec<uint8_t> vec =
      pfx_rust::syntax_parser::read_hex_string(*impl_->parser);
  return DataVector<uint8_t>(vec.begin(), vec.end());
}

uint32_t CPDF_RustSyntaxParser::GetDirectNum() {
  return pfx_rust::syntax_parser::get_direct_num(*impl_->parser);
}

bool CPDF_RustSyntaxParser::ParseIndirectObjectHeader(uint32_t& obj_num,
                                                      uint32_t& gen_num) {
  return pfx_rust::syntax_parser::parse_indirect_object_header(
      *impl_->parser, obj_num, gen_num);
}

FX_FILESIZE CPDF_RustSyntaxParser::FindTag(ByteStringView tag) {
  auto tag_span = tag.unsigned_span();
  rust::Slice<const uint8_t> tag_slice(tag_span);
  return pfx_rust::syntax_parser::find_tag(*impl_->parser, tag_slice);
}

bool CPDF_RustSyntaxParser::BackwardsSearchToWord(ByteStringView word,
                                                  FX_FILESIZE limit) {
  auto word_span = word.unsigned_span();
  rust::Slice<const uint8_t> word_slice(word_span);
  return pfx_rust::syntax_parser::backwards_search_to_word(*impl_->parser,
                                                           word_slice, limit);
}
