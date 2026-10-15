// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

use std::collections::BTreeMap;
use std::io::Cursor;

/// Maximum recursion depth allowed during nested object parsing.
pub const MAX_RECURSION_DEPTH: u32 = 64;

/// Default internal read buffer size for block streaming (512 bytes).
pub const DEFAULT_READ_BUFFER_SIZE: usize = 512;

/// Sentinel representation of an invalid object number in PDF references.
pub const INVALID_OBJ_NUM: u32 = 0xFFFF_FFFF;

/// Parsing mode controlling recovery behavior on malformed syntax.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ParseType {
    /// Strict parsing conforming to standard rules.
    Strict,
    /// Loose parsing with lenient recovery for corrupted documents.
    Loose,
}

/// Abstract PDF object representation.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum PdfObject {
    /// Null object (`null`).
    Null,
    /// Boolean object (`true` or `false`).
    Boolean(bool),
    /// Numeric literal preserved as exact token string.
    Number(String),
    /// Indirect reference (`obj_num gen_num R`).
    Reference {
        /// PDF indirect object number.
        obj_num: u32,
        /// PDF object generation number.
        gen_num: u32,
    },
    /// Literal string enclosed in parentheses `(...)`.
    String(Vec<u8>),
    /// Hexadecimal string enclosed in angle brackets `<...>`.
    HexString(Vec<u8>),
    /// PDF Name object beginning with `/`, stored decoded.
    Name(String),
    /// Array object enclosed in `[...]`.
    Array(Vec<PdfObject>),
    /// Dictionary object enclosed in `<< ... >>`.
    Dictionary(PdfDictionary),
    /// Stream object composed of a dictionary and raw payload.
    Stream(PdfStream),
}

impl PdfObject {
    /// Returns true if the object is a stream variant.
    pub fn is_stream(&self) -> bool {
        matches!(self, PdfObject::Stream(_))
    }
}

/// PDF Dictionary mapping name keys to `PdfObject` values.
#[derive(Debug, Clone, PartialEq, Eq, Default)]
pub struct PdfDictionary {
    entries: BTreeMap<String, PdfObject>,
}

impl PdfDictionary {
    /// Creates a new empty dictionary.
    pub fn new() -> Self {
        Self { entries: BTreeMap::new() }
    }

    /// Inserts a key-value entry into the dictionary.
    pub fn insert(&mut self, key: String, val: PdfObject) {
        self.entries.insert(key, val);
    }

    /// Returns a reference to the value associated with the specified key.
    pub fn get(&self, key: &str) -> Option<&PdfObject> {
        self.entries.get(key)
    }

    /// Parses and returns integer value for key, if present and numeric.
    pub fn get_integer(&self, key: &str) -> Option<i64> {
        match self.get(key)? {
            PdfObject::Number(s) => s.parse::<i64>().ok(),
            _ => None,
        }
    }

    /// Returns an immutable reference to the inner map.
    pub fn entries(&self) -> &BTreeMap<String, PdfObject> {
        &self.entries
    }
}

/// PDF Stream representation containing metadata dictionary and raw byte data.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct PdfStream {
    /// Associated stream dictionary containing `/Length` and filter parameters.
    pub dict: PdfDictionary,
    /// Raw uncompressed or stream byte content.
    pub data: Vec<u8>,
}

/// PDF Indirect Object definition (`obj_num gen_num obj ... endobj`).
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct IndirectObject {
    /// Object number.
    pub obj_num: u32,
    /// Generation number.
    pub gen_num: u32,
    /// Object payload.
    pub body: PdfObject,
}

/// Token result returned by lexical scanner.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct WordResult {
    /// Raw byte token.
    pub word: Vec<u8>,
    /// Whether token consists exclusively of numeric characters (`0-9`, `+`,
    /// `-`, `.`).
    pub is_number: bool,
}

impl WordResult {
    /// Returns the token converted to a UTF-8 string slice if valid, or empty
    /// string.
    pub fn as_str(&self) -> &str {
        std::str::from_utf8(&self.word).unwrap_or("")
    }
}

/// Abstract seekable read stream interface.
pub trait SeekableReadStream {
    /// Reads up to `buffer.len()` bytes starting at byte `offset`.
    fn read_block_at_offset(&mut self, buffer: &mut [u8], offset: i64) -> bool;
    /// Returns total stream size in bytes.
    fn get_size(&self) -> i64;
}

impl<T: AsRef<[u8]>> SeekableReadStream for Cursor<T> {
    fn read_block_at_offset(&mut self, buffer: &mut [u8], offset: i64) -> bool {
        let slice = self.get_ref().as_ref();
        if offset < 0 || offset as usize > slice.len() {
            return false;
        }
        let start = offset as usize;
        let available = slice.len().saturating_sub(start);
        if buffer.len() > available {
            return false;
        }
        buffer.copy_from_slice(&slice[start..start + buffer.len()]);
        true
    }

    fn get_size(&self) -> i64 {
        self.get_ref().as_ref().len() as i64
    }
}

/// PDF whitespace character classifier per ISO 32000-1 §7.2.2.
#[inline]
pub fn pdf_char_is_whitespace(c: u8) -> bool {
    matches!(c, 0x00 | 0x09 | 0x0A | 0x0C | 0x0D | 0x20 | 0x80 | 0xFF)
}

/// PDF numeric character classifier (`0-9`, `+`, `-`, `.`).
#[inline]
pub fn pdf_char_is_numeric(c: u8) -> bool {
    matches!(c, b'0'..=b'9' | b'+' | b'-' | b'.')
}

/// PDF delimiter character classifier per ISO 32000-1 §7.2.2.
#[inline]
pub fn pdf_char_is_delimiter(c: u8) -> bool {
    matches!(c, b'%' | b'(' | b')' | b'/' | b'<' | b'>' | b'[' | b']' | b'{' | b'}')
}

/// PDF line ending character classifier (`\r` or `\n`).
#[inline]
pub fn pdf_char_is_line_ending(c: u8) -> bool {
    matches!(c, b'\r' | b'\n')
}

/// PDF regular / other character classifier.
#[inline]
pub fn pdf_char_is_other(c: u8) -> bool {
    !pdf_char_is_whitespace(c) && !pdf_char_is_numeric(c) && !pdf_char_is_delimiter(c)
}

/// Decodes PDF `#xx` escape sequences in name objects.
pub fn pdf_name_decode(orig: &[u8]) -> String {
    let mut out = Vec::with_capacity(orig.len());
    let mut i = 0;
    while i < orig.len() {
        if orig[i] == b'#' && i + 2 < orig.len() {
            if let (Some(h1), Some(h2)) = (hex_digit_val(orig[i + 1]), hex_digit_val(orig[i + 2])) {
                out.push((h1 << 4) | h2);
                i += 3;
                continue;
            }
        }
        out.push(orig[i]);
        i += 1;
    }
    String::from_utf8_lossy(&out).into_owned()
}

fn hex_digit_val(c: u8) -> Option<u8> {
    match c {
        b'0'..=b'9' => Some(c - b'0'),
        b'a'..=b'f' => Some(c - b'a' + 10),
        b'A'..=b'F' => Some(c - b'A' + 10),
        _ => None,
    }
}

fn octal_digit_val(c: u8) -> Option<u32> {
    match c {
        b'0'..=b'7' => Some((c - b'0') as u32),
        _ => None,
    }
}

/// PDF syntax parser operating over a seekable byte stream.
pub struct SyntaxParser<S: SeekableReadStream> {
    stream: S,
    header_offset: i64,
    file_len: i64,
    pos: i64,
    file_buf: Vec<u8>,
    buf_offset: i64,
    read_buffer_size: usize,
    recursion_depth: u32,
    trailer_ends: Option<Vec<i64>>,
}

impl<S: SeekableReadStream> SyntaxParser<S> {
    /// Creates a new syntax parser with header offset 0.
    pub fn new(stream: S) -> Self {
        Self::with_header_offset(stream, 0)
    }

    /// Creates a new syntax parser with an explicit document header offset.
    pub fn with_header_offset(stream: S, header_offset: i64) -> Self {
        let file_len = stream.get_size();
        assert!(header_offset <= file_len);
        Self {
            stream,
            header_offset,
            file_len,
            pos: 0,
            file_buf: Vec::new(),
            buf_offset: 0,
            read_buffer_size: DEFAULT_READ_BUFFER_SIZE,
            recursion_depth: 0,
            trailer_ends: None,
        }
    }

    /// Overrides default internal read buffer block size.
    pub fn set_read_buffer_size(&mut self, size: usize) {
        self.read_buffer_size = size;
    }

    /// Returns the current parser position relative to document header.
    pub fn get_pos(&self) -> i64 {
        self.pos
    }

    /// Sets parser position, clamped to `[0, file_len]`.
    pub fn set_pos(&mut self, pos: i64) {
        let clamped = pos.clamp(0, self.file_len);
        self.pos = clamped;
    }

    /// Returns logical document size (`file_len - header_offset`).
    pub fn get_document_size(&self) -> i64 {
        self.file_len - self.header_offset
    }

    /// Enables recording traversed trailer ends during `%EOF` searches.
    pub fn enable_trailer_ends_recording(&mut self) {
        self.trailer_ends = Some(Vec::new());
    }

    /// Consumes and returns recorded trailer ends byte offsets.
    pub fn take_trailer_ends(&mut self) -> Option<Vec<i64>> {
        self.trailer_ends.take()
    }

    fn is_position_read(&self, pos: i64) -> bool {
        self.buf_offset <= pos && pos < (self.buf_offset + self.file_buf.len() as i64)
    }

    fn read_block_at(&mut self, read_pos: i64) -> bool {
        if read_pos >= self.file_len {
            return false;
        }
        let mut read_size = self.read_buffer_size;
        if read_pos.saturating_add(read_size as i64) > self.file_len {
            read_size = (self.file_len - read_pos) as usize;
        }

        self.file_buf.resize(read_size, 0);
        if !self.stream.read_block_at_offset(&mut self.file_buf, read_pos) {
            self.file_buf.clear();
            return false;
        }
        self.buf_offset = read_pos;
        true
    }

    /// Reads next single character advancing position by 1.
    pub fn get_next_char(&mut self) -> Option<u8> {
        let abs_pos = self.pos + self.header_offset;
        if abs_pos >= self.file_len {
            return None;
        }

        if !self.is_position_read(abs_pos) && !self.read_block_at(abs_pos) {
            return None;
        }

        let ch = self.file_buf[(abs_pos - self.buf_offset) as usize];
        self.pos += 1;
        Some(ch)
    }

    /// Reads character at specified position without altering current position.
    pub fn get_char_at(&mut self, pos: i64) -> Option<u8> {
        let saved_pos = self.pos;
        self.pos = pos;
        let res = self.get_next_char();
        self.pos = saved_pos;
        res
    }

    fn get_char_at_backward(&mut self, pos: i64) -> Option<u8> {
        let abs_pos = pos + self.header_offset;
        if abs_pos >= self.file_len || abs_pos < 0 {
            return None;
        }

        if !self.is_position_read(abs_pos) {
            let block_start = if abs_pos >= DEFAULT_READ_BUFFER_SIZE as i64 {
                abs_pos - DEFAULT_READ_BUFFER_SIZE as i64 + 1
            } else {
                0
            };
            if !self.read_block_at(block_start) || !self.is_position_read(abs_pos) {
                return None;
            }
        }
        Some(self.file_buf[(abs_pos - self.buf_offset) as usize])
    }

    /// Reads contiguous block of bytes advancing stream position by buffer
    /// length.
    pub fn read_block(&mut self, buffer: &mut [u8]) -> bool {
        if !self.stream.read_block_at_offset(buffer, self.pos + self.header_offset) {
            return false;
        }
        self.pos += buffer.len() as i64;
        true
    }

    /// Advances parser position past the next line ending (`\n`, `\r`, or
    /// `\r\n`).
    pub fn to_next_line(&mut self) {
        while let Some(ch) = self.get_next_char() {
            if ch == b'\n' {
                break;
            }
            if ch == b'\r' {
                if let Some(next) = self.get_next_char() {
                    if next != b'\n' {
                        self.pos -= 1;
                    }
                }
                break;
            }
        }
    }

    /// Advances parser position to start of next non-whitespace, non-comment
    /// token.
    pub fn to_next_word(&mut self) {
        if self.trailer_ends.is_some() {
            self.recording_to_next_word();
            return;
        }

        let mut ch = match self.get_next_char() {
            Some(c) => c,
            None => return,
        };

        loop {
            while pdf_char_is_whitespace(ch) {
                match self.get_next_char() {
                    Some(c) => ch = c,
                    None => return,
                }
            }

            if ch != b'%' {
                break;
            }

            loop {
                match self.get_next_char() {
                    Some(c) => {
                        if pdf_char_is_line_ending(c) {
                            break;
                        }
                    }
                    None => return,
                }
            }
            match self.get_next_char() {
                Some(c) => ch = c,
                None => return,
            }
        }
        self.pos -= 1;
    }

    fn recording_to_next_word(&mut self) {
        #[derive(Copy, Clone, PartialEq, Eq)]
        enum EofState {
            Initial,
            NonPercent,
            Percent,
            E,
            O,
            F,
            Invalid,
        }

        let mut eof_state = EofState::Initial;
        while let Some(mut ch) = self.get_next_char() {
            match eof_state {
                EofState::Initial => {
                    if !pdf_char_is_whitespace(ch) {
                        eof_state =
                            if ch == b'%' { EofState::Percent } else { EofState::NonPercent };
                    }
                }
                EofState::NonPercent => {}
                EofState::Percent => {
                    if ch == b'E' {
                        eof_state = EofState::E;
                    } else if ch != b'%' {
                        eof_state = EofState::Invalid;
                    }
                }
                EofState::E => {
                    eof_state = if ch == b'O' { EofState::O } else { EofState::Invalid };
                }
                EofState::O => {
                    eof_state = if ch == b'F' { EofState::F } else { EofState::Invalid };
                }
                EofState::F => {
                    if ch == b'\r' {
                        if let Some(next) = self.get_next_char() {
                            if next != b'\n' {
                                ch = b'\r';
                                self.pos -= 1;
                            } else {
                                ch = b'\n';
                            }
                        }
                    }
                    if ch == b'\r' || ch == b'\n' {
                        if let Some(ref mut ends) = self.trailer_ends {
                            ends.push(self.pos);
                        }
                    }
                    eof_state = EofState::Invalid;
                }
                EofState::Invalid => {}
            }
            if pdf_char_is_line_ending(ch) {
                eof_state = EofState::Initial;
            }
            if eof_state == EofState::NonPercent {
                break;
            }
        }
        self.pos -= 1;
    }

    fn get_next_word_internal(&mut self) -> WordResult {
        let mut word_buffer = Vec::with_capacity(64);
        let mut is_number = true;

        self.to_next_word();
        let ch = match self.get_next_char() {
            Some(c) => c,
            None => {
                return WordResult { word: Vec::new(), is_number };
            }
        };

        if pdf_char_is_delimiter(ch) {
            is_number = false;
            word_buffer.push(ch);

            if ch == b'/' {
                while let Some(c) = self.get_next_char() {
                    if !pdf_char_is_other(c) && !pdf_char_is_numeric(c) {
                        self.pos -= 1;
                        return WordResult { word: word_buffer, is_number };
                    }
                    if word_buffer.len() < 256 {
                        word_buffer.push(c);
                    }
                }
                return WordResult { word: word_buffer, is_number };
            } else if ch == b'<' {
                if let Some(c) = self.get_next_char() {
                    if c == b'<' {
                        word_buffer.push(c);
                    } else {
                        self.pos -= 1;
                    }
                }
                return WordResult { word: word_buffer, is_number };
            } else if ch == b'>' {
                if let Some(c) = self.get_next_char() {
                    if c == b'>' {
                        word_buffer.push(c);
                    } else {
                        self.pos -= 1;
                    }
                }
                return WordResult { word: word_buffer, is_number };
            }
            return WordResult { word: word_buffer, is_number };
        }

        let mut curr = ch;
        loop {
            if word_buffer.len() < 256 {
                word_buffer.push(curr);
            }
            if !pdf_char_is_numeric(curr) {
                is_number = false;
            }
            match self.get_next_char() {
                Some(next) => {
                    if pdf_char_is_delimiter(next) || pdf_char_is_whitespace(next) {
                        self.pos -= 1;
                        break;
                    }
                    curr = next;
                }
                None => break,
            }
        }

        WordResult { word: word_buffer, is_number }
    }

    /// Reads and returns the next token.
    pub fn get_next_word(&mut self) -> WordResult {
        self.get_next_word_internal()
    }

    /// Peeks and returns the next token without advancing position.
    pub fn peek_next_word(&mut self) -> WordResult {
        let saved_pos = self.pos;
        let res = self.get_next_word();
        self.pos = saved_pos;
        res
    }

    /// Convenience wrapper reading next word as UTF-8 string.
    pub fn get_keyword(&mut self) -> String {
        let res = self.get_next_word();
        String::from_utf8_lossy(&res.word).into_owned()
    }

    /// Parses literal string starting after opening parenthesis `(`.
    pub fn read_string(&mut self) -> Vec<u8> {
        let mut ch = match self.get_next_char() {
            Some(c) => c,
            None => return Vec::new(),
        };

        #[derive(Copy, Clone, PartialEq, Eq)]
        enum ReadStatus {
            Normal,
            Backslash,
            Octal,
            FinishOctal,
            CarriageReturn,
        }

        let mut buf = Vec::new();
        let mut par_level: i32 = 0;
        let mut status = ReadStatus::Normal;
        let mut esc_code: u32 = 0;

        loop {
            match status {
                ReadStatus::Normal => {
                    if ch == b')' {
                        if par_level == 0 {
                            return buf;
                        }
                        par_level -= 1;
                    } else if ch == b'(' {
                        par_level += 1;
                    }
                    if ch == b'\\' {
                        status = ReadStatus::Backslash;
                    } else {
                        buf.push(ch);
                    }
                }
                ReadStatus::Backslash => {
                    if let Some(digit) = octal_digit_val(ch) {
                        esc_code = digit;
                        status = ReadStatus::Octal;
                    } else if ch == b'\r' {
                        status = ReadStatus::CarriageReturn;
                    } else {
                        match ch {
                            b'n' => buf.push(b'\n'),
                            b'r' => buf.push(b'\r'),
                            b't' => buf.push(b'\t'),
                            b'b' => buf.push(0x08),
                            b'f' => buf.push(0x0C),
                            b'\n' => {} // Line break directly following \ is ignored
                            _ => buf.push(ch),
                        }
                        status = ReadStatus::Normal;
                    }
                }
                ReadStatus::Octal => {
                    if let Some(digit) = octal_digit_val(ch) {
                        esc_code = esc_code * 8 + digit;
                        status = ReadStatus::FinishOctal;
                    } else {
                        buf.push(esc_code as u8);
                        status = ReadStatus::Normal;
                        continue;
                    }
                }
                ReadStatus::FinishOctal => {
                    status = ReadStatus::Normal;
                    if let Some(digit) = octal_digit_val(ch) {
                        esc_code = esc_code * 8 + digit;
                        buf.push(esc_code as u8);
                    } else {
                        buf.push(esc_code as u8);
                        continue;
                    }
                }
                ReadStatus::CarriageReturn => {
                    status = ReadStatus::Normal;
                    if ch != b'\n' {
                        continue;
                    }
                }
            }

            match self.get_next_char() {
                Some(next) => ch = next,
                None => break,
            }
        }
        let _ = self.get_next_char();
        buf
    }

    /// Parses hexadecimal string starting after opening bracket `<`.
    pub fn read_hex_string(&mut self) -> Vec<u8> {
        let mut ch = match self.get_next_char() {
            Some(c) => c,
            None => return Vec::new(),
        };

        let mut buf = Vec::new();
        let mut first = true;
        let mut code: u8 = 0;

        loop {
            if ch == b'>' {
                break;
            }

            if let Some(val) = hex_digit_val(ch) {
                if first {
                    code = val * 16;
                } else {
                    code += val;
                    buf.push(code);
                }
                first = !first;
            }

            match self.get_next_char() {
                Some(next) => ch = next,
                None => break,
            }
        }

        if !first {
            buf.push(code);
        }
        buf
    }

    /// Parses direct unsigned integer token.
    pub fn get_direct_num(&mut self) -> u32 {
        let wr = self.get_next_word_internal();
        if !wr.is_number {
            return 0;
        }
        wr.as_str().parse::<u32>().unwrap_or(0)
    }

    /// Parses next complete object body using loose mode.
    pub fn get_object_body(&mut self) -> Option<PdfObject> {
        self.get_object_body_internal(ParseType::Loose)
    }

    fn get_object_body_internal(&mut self, parse_type: ParseType) -> Option<PdfObject> {
        if self.recursion_depth >= MAX_RECURSION_DEPTH {
            return None;
        }
        self.recursion_depth += 1;
        let res = self.get_object_body_impl(parse_type);
        self.recursion_depth -= 1;
        res
    }

    fn get_object_body_impl(&mut self, parse_type: ParseType) -> Option<PdfObject> {
        let saved_obj_pos = self.pos;
        let word_res = self.get_next_word();
        if word_res.word.is_empty() {
            return None;
        }

        if word_res.is_number {
            let saved_num_pos = self.pos;
            let next_word = self.get_next_word();
            if next_word.is_number {
                let next_word2 = self.get_next_word();
                if next_word2.word == b"R" {
                    let refnum = word_res.as_str().parse::<u32>().ok()?;
                    let gennum = next_word.as_str().parse::<u32>().ok()?;
                    if refnum == INVALID_OBJ_NUM {
                        return None;
                    }
                    return Some(PdfObject::Reference { obj_num: refnum, gen_num: gennum });
                }
            }
            self.pos = saved_num_pos;
            return Some(PdfObject::Number(word_res.as_str().to_string()));
        }

        match word_res.word.as_slice() {
            b"true" => return Some(PdfObject::Boolean(true)),
            b"false" => return Some(PdfObject::Boolean(false)),
            b"null" => return Some(PdfObject::Null),
            b"(" => {
                let s = self.read_string();
                return Some(PdfObject::String(s));
            }
            b"<" => {
                let s = self.read_hex_string();
                return Some(PdfObject::HexString(s));
            }
            b"[" => {
                let mut array = Vec::new();
                while let Some(obj) = self.get_object_body_internal(ParseType::Loose) {
                    if !obj.is_stream() {
                        array.push(obj);
                    }
                }
                let last_char = self.get_char_at(self.pos - 1);
                if parse_type == ParseType::Loose || last_char == Some(b']') {
                    return Some(PdfObject::Array(array));
                }
                return None;
            }
            b"<<" => {
                let mut dict = PdfDictionary::new();
                loop {
                    let inner = self.get_next_word();
                    if inner.word.is_empty() {
                        return None;
                    }

                    let saved_pos = self.pos - inner.word.len() as i64;
                    if inner.word == b">>" {
                        break;
                    }
                    if inner.word == b"endobj" {
                        self.pos = saved_pos;
                        break;
                    }
                    if inner.word.first() != Some(&b'/') {
                        continue;
                    }

                    let key_raw = pdf_name_decode(&inner.word);
                    if key_raw.is_empty() && parse_type == ParseType::Loose {
                        continue;
                    }

                    let val = match self.get_object_body_internal(ParseType::Loose) {
                        Some(v) => v,
                        None => {
                            if parse_type == ParseType::Loose {
                                continue;
                            }
                            self.to_next_line();
                            return None;
                        }
                    };

                    if key_raw.len() > 1 && !val.is_stream() {
                        dict.insert(key_raw[1..].to_string(), val);
                    }
                }

                let saved_stream_pos = self.pos;
                let next_word = self.get_next_word();
                if next_word.word != b"stream" {
                    self.pos = saved_stream_pos;
                    return Some(PdfObject::Dictionary(dict));
                }

                return self.read_stream(dict).map(PdfObject::Stream);
            }
            b">>" => {
                self.pos = saved_obj_pos;
                return None;
            }
            _ => {
                if word_res.word.first() == Some(&b'/') {
                    let decoded = pdf_name_decode(&word_res.word[1..]);
                    return Some(PdfObject::Name(decoded));
                }
            }
        }

        None
    }

    /// Parses indirect object header and body (`obj_num gen_num obj ...`).
    pub fn get_indirect_object(&mut self, parse_type: ParseType) -> Option<IndirectObject> {
        let saved_pos = self.pos;

        let objnum_res = self.get_next_word();
        if !objnum_res.is_number || objnum_res.word.is_empty() {
            self.pos = saved_pos;
            return None;
        }
        let objnum = objnum_res.as_str().parse::<u32>().ok()?;

        let gennum_res = self.get_next_word();
        if !gennum_res.is_number || gennum_res.word.is_empty() {
            self.pos = saved_pos;
            return None;
        }
        let gennum = gennum_res.as_str().parse::<u32>().ok()?;

        if self.get_keyword() != "obj" {
            self.pos = saved_pos;
            return None;
        }

        let body = self.get_object_body_internal(parse_type)?;
        Some(IndirectObject { obj_num: objnum, gen_num: gennum, body })
    }

    fn read_eol_markers(&mut self, pos: i64) -> usize {
        let byte1 = self.get_char_at(pos);
        let byte2 = self.get_char_at(pos + 1);

        if byte1 == Some(b'\r') && byte2 == Some(b'\n') {
            2
        } else if byte1 == Some(b'\r') || byte1 == Some(b'\n') {
            1
        } else {
            0
        }
    }

    fn read_stream(&mut self, dict: PdfDictionary) -> Option<PdfStream> {
        let mut len: i64 = dict.get_integer("Length").unwrap_or(-1);

        self.to_next_line();
        let stream_start_pos = self.pos;

        if len > 0 {
            if self.pos.checked_add(len).map_or(true, |end| end >= self.file_len) {
                len = -1;
            }
        }

        let mut data = Vec::new();
        if len > 0 {
            data.resize(len as usize, 0);
            if !self.read_block(&mut data) {
                return None;
            }
        }

        if len >= 0 {
            let eol_len = self.read_eol_markers(self.pos);
            self.pos += eol_len as i64;

            let wr = self.get_next_word_internal();
            if wr.word != b"endstream" {
                data.clear();
                len = -1;
                self.pos = stream_start_pos;
            }
        }

        if len < 0 {
            let stream_end_pos = self.find_stream_end_pos()?;
            len = stream_end_pos - stream_start_pos;
            if len < 0 {
                return None;
            }
            if len > 0 {
                self.pos = stream_start_pos;
                data.resize(len as usize, 0);
                if !self.read_block(&mut data) {
                    return None;
                }
            }
        }

        let end_stream_offset = self.pos;
        let wr = self.get_next_word_internal();

        // Allow whitespace after endstream and before a newline.
        while let Some(ch) = self.get_next_char() {
            if !pdf_char_is_whitespace(ch) || pdf_char_is_line_ending(ch) {
                break;
            }
        }
        self.pos -= 1;

        let num_markers = self.read_eol_markers(self.pos);
        if wr.word == b"endobj" && num_markers != 0 {
            self.pos = end_stream_offset;
        }

        Some(PdfStream { dict, data })
    }

    fn find_stream_end_pos(&mut self) -> Option<i64> {
        let end_stream_offset = self.find_word_pos(b"endstream");
        let end_obj_offset = self.find_word_pos(b"endobj");

        let mut target_offset = match (end_stream_offset, end_obj_offset) {
            (None, None) => return None,
            (Some(s), None) => s,
            (None, Some(o)) => o,
            (Some(s), Some(o)) => s.min(o),
        };

        let num_markers2 = self.read_eol_markers(target_offset - 2);
        if num_markers2 == 2 {
            target_offset -= 2;
        } else {
            let num_markers1 = self.read_eol_markers(target_offset - 1);
            if num_markers1 == 1 {
                target_offset -= 1;
            }
        }

        if target_offset < self.pos {
            return None;
        }
        Some(target_offset)
    }

    /// Finds next occurrence of `tag` advancing parser position.
    pub fn find_tag(&mut self, tag: &[u8]) -> Option<i64> {
        assert!(!tag.is_empty());
        let start_pos = self.pos;

        loop {
            let match_start_pos = self.pos;
            let mut match_found = true;

            for &expected in tag {
                match self.get_next_char() {
                    Some(ch) if ch == expected => {}
                    _ => {
                        match_found = false;
                        break;
                    }
                }
            }

            if match_found {
                return Some(match_start_pos - start_pos);
            }

            self.pos = match_start_pos + 1;
            if self.pos >= self.file_len {
                return None;
            }
        }
    }

    /// Validates whether word match satisfies delimiter / whitespace boundary
    /// rules.
    pub fn is_whole_word(
        &mut self,
        start_pos: i64,
        limit: i64,
        tag: &[u8],
        check_keyword: bool,
    ) -> bool {
        let tag_len = tag.len() as i64;
        let check_left = !pdf_char_is_delimiter(tag[0]) && !pdf_char_is_whitespace(tag[0]);
        let check_right = !pdf_char_is_delimiter(tag[tag.len() - 1])
            && !pdf_char_is_whitespace(tag[tag.len() - 1]);

        if check_right && start_pos + tag_len <= limit {
            if let Some(ch) = self.get_char_at(start_pos + tag_len) {
                if pdf_char_is_numeric(ch)
                    || pdf_char_is_other(ch)
                    || (check_keyword && pdf_char_is_delimiter(ch))
                {
                    return false;
                }
            }
        }

        if check_left && start_pos > 0 {
            if let Some(ch) = self.get_char_at(start_pos - 1) {
                if pdf_char_is_numeric(ch)
                    || pdf_char_is_other(ch)
                    || (check_keyword && pdf_char_is_delimiter(ch))
                {
                    return false;
                }
            }
        }

        true
    }

    /// Finds exact word position matching whole word boundary conditions.
    pub fn find_word_pos(&mut self, word: &[u8]) -> Option<i64> {
        let saved_pos = self.pos;
        while let Some(_offset) = self.find_tag(word) {
            let found_pos = self.pos - word.len() as i64;
            if self.is_whole_word(found_pos, self.file_len, word, true) {
                self.pos = saved_pos;
                return Some(found_pos);
            }
        }
        self.pos = saved_pos;
        None
    }

    /// Backwards search from current position to matching whole word.
    pub fn backwards_search_to_word(&mut self, word: &[u8], limit: i64) -> bool {
        let tag_len = word.len() as i64;
        if tag_len == 0 {
            return false;
        }

        let origin_pos = self.pos;
        let mut pos = self.pos;
        let mut offset = tag_len - 1;

        loop {
            if limit > 0 && pos <= origin_pos - limit {
                return false;
            }

            let byte = match self.get_char_at_backward(pos) {
                Some(b) => b,
                None => return false,
            };

            if byte == word[offset as usize] {
                offset -= 1;
                if offset >= 0 {
                    pos -= 1;
                    continue;
                }
                if self.is_whole_word(pos, limit, word, false) {
                    self.pos = pos;
                    return true;
                }
            }
            offset = if byte == word[(tag_len - 1) as usize] { tag_len - 2 } else { tag_len - 1 };
            pos -= 1;
            if pos < 0 {
                return false;
            }
        }
    }
}

/// Opaque wrapper struct holding the Rust syntax parser.
pub struct RustSyntaxParser {
    parser: SyntaxParser<Cursor<Vec<u8>>>,
}

#[cxx::bridge(namespace = "pfx_rust::syntax_parser")]
pub mod ffi {
    /// Token word result passed across FFI.
    pub struct WordResult {
        /// Extracted token bytes.
        pub word: Vec<u8>,
        /// Whether token is numeric.
        pub is_number: bool,
    }

    extern "Rust" {
        type RustSyntaxParser;

        fn create_syntax_parser(data: &[u8], header_offset: i64) -> Box<RustSyntaxParser>;

        fn get_pos(parser: &RustSyntaxParser) -> i64;
        fn set_pos(parser: &mut RustSyntaxParser, pos: i64);
        fn get_document_size(parser: &RustSyntaxParser) -> i64;

        fn get_next_char(parser: &mut RustSyntaxParser, ch: &mut u8) -> bool;
        fn get_char_at(parser: &mut RustSyntaxParser, pos: i64, ch: &mut u8) -> bool;
        fn to_next_line(parser: &mut RustSyntaxParser);
        fn to_next_word(parser: &mut RustSyntaxParser);

        fn get_next_word(parser: &mut RustSyntaxParser) -> WordResult;
        fn peek_next_word(parser: &mut RustSyntaxParser) -> WordResult;
        fn get_keyword(parser: &mut RustSyntaxParser) -> String;

        fn read_string(parser: &mut RustSyntaxParser) -> Vec<u8>;
        fn read_hex_string(parser: &mut RustSyntaxParser) -> Vec<u8>;
        fn get_direct_num(parser: &mut RustSyntaxParser) -> u32;

        fn parse_indirect_object_header(
            parser: &mut RustSyntaxParser,
            obj_num: &mut u32,
            gen_num: &mut u32,
        ) -> bool;

        fn find_tag(parser: &mut RustSyntaxParser, tag: &[u8]) -> i64;
        fn backwards_search_to_word(parser: &mut RustSyntaxParser, word: &[u8], limit: i64)
            -> bool;
    }
}

fn create_syntax_parser(data: &[u8], header_offset: i64) -> Box<RustSyntaxParser> {
    let cursor = Cursor::new(data.to_vec());
    let parser = SyntaxParser::with_header_offset(cursor, header_offset);
    Box::new(RustSyntaxParser { parser })
}

fn get_pos(parser: &RustSyntaxParser) -> i64 {
    parser.parser.get_pos()
}

fn set_pos(parser: &mut RustSyntaxParser, pos: i64) {
    parser.parser.set_pos(pos);
}

fn get_document_size(parser: &RustSyntaxParser) -> i64 {
    parser.parser.get_document_size()
}

fn get_next_char(parser: &mut RustSyntaxParser, ch: &mut u8) -> bool {
    match parser.parser.get_next_char() {
        Some(c) => {
            *ch = c;
            true
        }
        None => false,
    }
}

fn get_char_at(parser: &mut RustSyntaxParser, pos: i64, ch: &mut u8) -> bool {
    match parser.parser.get_char_at(pos) {
        Some(c) => {
            *ch = c;
            true
        }
        None => false,
    }
}

fn to_next_line(parser: &mut RustSyntaxParser) {
    parser.parser.to_next_line();
}

fn to_next_word(parser: &mut RustSyntaxParser) {
    parser.parser.to_next_word();
}

fn get_next_word(parser: &mut RustSyntaxParser) -> ffi::WordResult {
    let wr = parser.parser.get_next_word();
    ffi::WordResult { word: wr.word, is_number: wr.is_number }
}

fn peek_next_word(parser: &mut RustSyntaxParser) -> ffi::WordResult {
    let wr = parser.parser.peek_next_word();
    ffi::WordResult { word: wr.word, is_number: wr.is_number }
}

fn get_keyword(parser: &mut RustSyntaxParser) -> String {
    parser.parser.get_keyword()
}

fn read_string(parser: &mut RustSyntaxParser) -> Vec<u8> {
    parser.parser.read_string()
}

fn read_hex_string(parser: &mut RustSyntaxParser) -> Vec<u8> {
    parser.parser.read_hex_string()
}

fn get_direct_num(parser: &mut RustSyntaxParser) -> u32 {
    parser.parser.get_direct_num()
}

fn parse_indirect_object_header(
    parser: &mut RustSyntaxParser,
    obj_num: &mut u32,
    gen_num: &mut u32,
) -> bool {
    let saved_pos = parser.parser.get_pos();
    let o_wr = parser.parser.get_next_word();
    if !o_wr.is_number || o_wr.word.is_empty() {
        parser.parser.set_pos(saved_pos);
        return false;
    }
    let o = match o_wr.as_str().parse::<u32>() {
        Ok(val) => val,
        Err(_) => {
            parser.parser.set_pos(saved_pos);
            return false;
        }
    };

    let g_wr = parser.parser.get_next_word();
    if !g_wr.is_number || g_wr.word.is_empty() {
        parser.parser.set_pos(saved_pos);
        return false;
    }
    let g = match g_wr.as_str().parse::<u32>() {
        Ok(val) => val,
        Err(_) => {
            parser.parser.set_pos(saved_pos);
            return false;
        }
    };

    if parser.parser.get_keyword() != "obj" {
        parser.parser.set_pos(saved_pos);
        return false;
    }

    *obj_num = o;
    *gen_num = g;
    true
}

fn find_tag(parser: &mut RustSyntaxParser, tag: &[u8]) -> i64 {
    parser.parser.find_tag(tag).unwrap_or(-1)
}

fn backwards_search_to_word(parser: &mut RustSyntaxParser, word: &[u8], limit: i64) -> bool {
    parser.parser.backwards_search_to_word(word, limit)
}
