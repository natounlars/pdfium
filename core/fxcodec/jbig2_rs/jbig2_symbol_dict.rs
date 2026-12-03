// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use std::rc::Rc;

use crate::jbig2_arith_decoder::JBig2ArithCtx;
use crate::jbig2_image::CJBig2_Image;

// A symbol's bitmap. A symbol dictionary can export symbols of the
// dictionaries it refers to. Symbols are not modified once decoded, so such
// dictionaries share them instead of each holding a copy.
pub struct CJBig2_Symbol {
    image_: Box<CJBig2_Image>,
}

impl CJBig2_Symbol {
    // pdfium::MakeRetain<CJBig2_Symbol>(std::move(image))
    pub fn MakeRetain(image: Box<CJBig2_Image>) -> Rc<CJBig2_Symbol> {
        Rc::new(CJBig2_Symbol { image_: image })
    }

    pub fn image(&self) -> &CJBig2_Image {
        &self.image_
    }
}

pub struct CJBig2_SymbolDict {
    gb_contexts_: Vec<JBig2ArithCtx>,
    gr_contexts_: Vec<JBig2ArithCtx>,
    sdexsyms_: Vec<Option<Rc<CJBig2_Symbol>>>,
}

impl CJBig2_SymbolDict {
    pub fn new() -> Self {
        Self { gb_contexts_: Vec::new(), gr_contexts_: Vec::new(), sdexsyms_: Vec::new() }
    }

    // Adds a newly decoded symbol. `image` is null for a symbol without a
    // bitmap.
    pub fn AddImage(&mut self, image: Option<Box<CJBig2_Image>>) {
        self.sdexsyms_.push(image.map(CJBig2_Symbol::MakeRetain));
    }
    // Adds a symbol of another dictionary, as GetSymbol() returns it.
    pub fn AddSymbol(&mut self, symbol: Option<Rc<CJBig2_Symbol>>) {
        self.sdexsyms_.push(symbol);
    }

    pub fn NumImages(&self) -> usize {
        self.sdexsyms_.len()
    }
    pub fn GetImage(&self, index: usize) -> Option<&CJBig2_Image> {
        let symbol = &self.sdexsyms_[index];
        symbol.as_ref().map(|symbol| symbol.image())
    }
    // Null for a symbol without a bitmap.
    pub fn GetSymbol(&self, index: usize) -> &Option<Rc<CJBig2_Symbol>> {
        &self.sdexsyms_[index]
    }

    pub fn GbContexts(&self) -> &Vec<JBig2ArithCtx> {
        &self.gb_contexts_
    }
    pub fn GrContexts(&self) -> &Vec<JBig2ArithCtx> {
        &self.gr_contexts_
    }

    pub fn SetGbContexts(&mut self, gbContexts: Vec<JBig2ArithCtx>) {
        self.gb_contexts_ = gbContexts;
    }
    pub fn SetGrContexts(&mut self, grContexts: Vec<JBig2ArithCtx>) {
        self.gr_contexts_ = grContexts;
    }
}
