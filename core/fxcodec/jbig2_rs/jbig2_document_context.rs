// Copyright 2019 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

use std::collections::VecDeque;
use std::rc::Rc;

use crate::jbig2_context::CJBig2_Context;

// Holds per-document JBig2 related data.
pub struct JBig2_DocumentContext {
    // Most recently used first.
    global_contexts_: VecDeque<(u64, Rc<CJBig2_Context<'static>>)>,
}

impl JBig2_DocumentContext {
    pub fn new() -> Self {
        Self { global_contexts_: VecDeque::new() }
    }

    // Parsed global segment streams (the /JBIG2Globals of a PDF image), keyed
    // by the stream's cache key. All JBIG2 images in a document commonly share
    // one globals stream, so keeping the parsed result, including its symbol
    // dictionaries, lets later images skip decoding and parsing it, and skip
    // loading its data altogether.
    pub fn HasGlobalContext(&self, key: u64) -> bool {
        for entry in &self.global_contexts_ {
            if entry.0 == key {
                return true;
            }
        }
        false
    }

    pub fn GetGlobalContext(&mut self, key: u64) -> Option<Rc<CJBig2_Context<'static>>> {
        for it in 0..self.global_contexts_.len() {
            if self.global_contexts_[it].0 == key {
                let context = self.global_contexts_[it].1.clone();
                // global_contexts_.splice(global_contexts_.begin(),
                //                         global_contexts_, it);
                let entry = self.global_contexts_.remove(it).unwrap();
                self.global_contexts_.push_front(entry);
                return Some(context);
            }
        }
        None
    }

    pub fn AddGlobalContext(&mut self, key: u64, context: Rc<CJBig2_Context<'static>>) {
        // A parsed global stream retains its symbol dictionaries, which can be
        // large, so keep only a few.
        const kMaxGlobalContexts: usize = 2;
        while self.global_contexts_.len() >= kMaxGlobalContexts {
            self.global_contexts_.pop_back();
        }
        self.global_contexts_.push_front((key, context));
    }
}
