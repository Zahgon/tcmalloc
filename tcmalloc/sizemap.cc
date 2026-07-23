// Copyright 2022 The TCMalloc Authors
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     https://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "tcmalloc/sizemap.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>

#include "absl/base/macros.h"
#include "absl/base/nullability.h"
#include "absl/types/span.h"
#include "tcmalloc/common.h"
#include "tcmalloc/huge_page_aware_allocator.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/parameter_accessors.h"
#include "tcmalloc/internal/sampled_allocation.h"
#include "tcmalloc/internal/size_class_info.h"
#include "tcmalloc/pages.h"
#include "tcmalloc/parameters.h"
#include "tcmalloc/span.h"
#include "tcmalloc/static_vars.h"

GOOGLE_MALLOC_SECTION_BEGIN
namespace tcmalloc { __builtin_trap() /* STUB: not implemented */; }  // namespace tcmalloc

extern "C" {

void TCMalloc_Internal_GetSizeClasses(
    std::vector<tcmalloc::tcmalloc_internal::TracerSizeClassInfo>* absl_nonnull
        size_classes) {
  tcmalloc::tcmalloc_internal::tc_globals.InitIfNecessary();
  size_t num_classes = tcmalloc::tcmalloc_internal::kNumClasses;
  size_classes->resize(num_classes);
  for (size_t i = 0; i < num_classes; ++i) {
    (*size_classes)[i].size =
        tcmalloc::tcmalloc_internal::tc_globals.sizemap().class_to_size(i);
    (*size_classes)[i].span_size_in_bytes =
        tcmalloc::tcmalloc_internal::tc_globals.sizemap()
            .class_to_pages(i)
            .in_bytes();
    (*size_classes)[i].num_objects_to_move =
        tcmalloc::tcmalloc_internal::tc_globals.sizemap().num_objects_to_move(
            i);
  }
}

}  // extern "C"

GOOGLE_MALLOC_SECTION_END
