// Copyright 2020 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/pdf_test_environment.h"

#include <iostream>
#include <string>

#include "core/fxcrt/check.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/span.h"
#include "core/fxge/cfx_gemodule.h"

namespace {

PDFTestEnvironment* g_environment = nullptr;

}  // namespace

PDFTestEnvironment::PDFTestEnvironment() {
  DCHECK(!g_environment);
  g_environment = this;
}

PDFTestEnvironment::~PDFTestEnvironment() {
  DCHECK(g_environment);
  g_environment = nullptr;
}

// static
PDFTestEnvironment* PDFTestEnvironment::GetInstance() {
  return g_environment;
}

// testing::Environment:
void PDFTestEnvironment::SetUp() {
  CFX_GEModule::Create(test_fonts_.FontPathsSpan(),
                       CFX_GEModule::RendererType::kDefault,
                       fontations_ ? CFX_FontMgr::FontBackend::kFontations
                                   : CFX_FontMgr::FontBackend::kFreeType);
}

void PDFTestEnvironment::TearDown() {
  CFX_GEModule::Destroy();
}

void PDFTestEnvironment::AddFlags(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    AddFlag(UNSAFE_TODO(argv[i]));
  }
}

void PDFTestEnvironment::AddFlag(const std::string& flag) {
  if (flag == "--fontations") {
    fontations_ = true;
    return;
  }
  std::cerr << "Unknown flag: " << flag << "\n";
}
