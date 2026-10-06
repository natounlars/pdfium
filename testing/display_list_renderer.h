// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TESTING_DISPLAY_LIST_RENDERER_H_
#define TESTING_DISPLAY_LIST_RENDERER_H_

#include <memory>
#include <string>

#include "public/fpdfview.h"

class CFX_RenderDevice;
class CPDF_PageRenderContext;
class DisplayListDeviceDriver;

class DisplayListRenderer {
 public:
  // Convenience method for one-shot synchronous rendering of a page.
  static std::string RenderPage(FPDF_PAGE page,
                                FPDF_FORMHANDLE form,
                                int flags);

  DisplayListRenderer(FPDF_PAGE page, int width, int height, int flags);
  ~DisplayListRenderer();

  bool Start();
  void Finish(FPDF_FORMHANDLE form);

  std::string GetDisplayList() const;

 private:
  FPDF_PAGE const page_;
  int const width_;
  int const height_;
  int const flags_;
  std::unique_ptr<DisplayListDeviceDriver> driver_;
  DisplayListDeviceDriver* const driver_ptr_;
  std::unique_ptr<CFX_RenderDevice> device_;
  std::unique_ptr<CPDF_PageRenderContext> context_;
};

#endif  // TESTING_DISPLAY_LIST_RENDERER_H_
