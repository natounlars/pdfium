// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCRT_STRCMP_H_
#define CORE_FXCRT_STRCMP_H_

#include <string_view>

namespace fxcrt {

inline int fx_strcmp(const char* str1, const char* str2) {
    if (!str1 && !str2) {
        return 0;
    }
    if (str1 && !str2) {
        return 1;
    }
    if (!str1 && str2) {
        return -1;
    }

    return std::string_view(str1).compare(std::string_view(str2));
}

}

#endif  // CORE_FXCRT_STRCMP_H_
