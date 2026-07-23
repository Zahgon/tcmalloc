// Copyright 2019 The TCMalloc Authors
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

#include "tcmalloc/cpu_cache.h"

#include <stdlib.h>

#include <cstdint>
#include <new>

#include "absl/base/attributes.h"
#include "tcmalloc/experiment.h"
#include "tcmalloc/experiment_config.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/environment.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/percpu.h"
#include "tcmalloc/internal_malloc_extension.h"
#include "tcmalloc/parameters.h"
#include "tcmalloc/static_vars.h"
#include "tcmalloc/thread_cache.h"

GOOGLE_MALLOC_SECTION_BEGIN
namespace tcmalloc { __builtin_trap() /* STUB: not implemented */; }  // namespace tcmalloc

extern "C" void TCMalloc_Internal_ForceCpuCacheActivation() { __builtin_trap() /* STUB: not implemented */; }

extern "C" bool MallocExtension_Internal_GetPerCpuCachesActive() { __builtin_trap() /* STUB: not implemented */; }

extern "C" int32_t MallocExtension_Internal_GetMaxPerCpuCacheSize() { __builtin_trap() /* STUB: not implemented */; }

extern "C" void MallocExtension_Internal_SetMaxPerCpuCacheSize(int32_t value) { __builtin_trap() /* STUB: not implemented */; }
GOOGLE_MALLOC_SECTION_END
