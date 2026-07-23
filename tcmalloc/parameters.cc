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
#include "tcmalloc/parameters.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

#include "absl/base/attributes.h"
#include "absl/base/call_once.h"
#include "absl/base/const_init.h"
#include "absl/base/internal/spinlock.h"
#include "absl/time/time.h"
#include "tcmalloc/central_freelist.h"
#include "tcmalloc/common.h"
#include "tcmalloc/cpu_cache.h"
#include "tcmalloc/experiment.h"
#include "tcmalloc/experiment_config.h"
#include "tcmalloc/huge_page_aware_allocator.h"
#include "tcmalloc/huge_page_filler.h"
#include "tcmalloc/huge_pages.h"
#include "tcmalloc/internal/allocation_guard.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/environment.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/parameter_accessors.h"
#include "tcmalloc/internal_malloc_extension.h"
#include "tcmalloc/malloc_extension.h"
#include "tcmalloc/page_allocator.h"
#include "tcmalloc/static_vars.h"
#include "tcmalloc/thread_cache.h"

GOOGLE_MALLOC_SECTION_BEGIN
namespace tcmalloc { __builtin_trap() /* STUB: not implemented */; }  // namespace tcmalloc

using tcmalloc::tcmalloc_internal::Parameters;
using tcmalloc::tcmalloc_internal::tc_globals;

extern "C" {

int64_t MallocExtension_Internal_GetProfileSamplingInterval() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_SetProfileSamplingInterval(int64_t value) { __builtin_trap() /* STUB: not implemented */; }

int64_t MallocExtension_Internal_GetGuardedSamplingInterval() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_SetGuardedSamplingInterval(int64_t value) { __builtin_trap() /* STUB: not implemented */; }

int64_t MallocExtension_Internal_GetMaxTotalThreadCacheBytes() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_SetMaxTotalThreadCacheBytes(int64_t value) { __builtin_trap() /* STUB: not implemented */; }

bool MallocExtension_Internal_GetBackgroundProcessActionsEnabled() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_SetBackgroundProcessActionsEnabled(bool value) { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_GetBackgroundProcessSleepInterval(
    absl::Duration* ret) { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_SetBackgroundProcessSleepInterval(
    absl::Duration value) { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_GetSkipSubreleaseShortInterval(
    absl::Duration* ret) { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_SetSkipSubreleaseShortInterval(
    absl::Duration value) { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_GetSkipSubreleaseLongInterval(
    absl::Duration* ret) { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_SetSkipSubreleaseLongInterval(
    absl::Duration value) { __builtin_trap() /* STUB: not implemented */; }

tcmalloc::MallocExtension::BytesPerSecond
MallocExtension_Internal_GetBackgroundReleaseRate() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension_Internal_SetBackgroundReleaseRate(
    tcmalloc::MallocExtension::BytesPerSecond rate) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetBackgroundReleaseRate(size_t value) { __builtin_trap() /* STUB: not implemented */; }

uint64_t TCMalloc_Internal_GetHeapSizeHardLimit() { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetHPAASubrelease() { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetReleasePartialAllocPagesEnabled() { __builtin_trap() /* STUB: not implemented */; }

int32_t TCMalloc_Internal_GetBackSizeThresholdBytes() { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetReleasePagesFromHugeRegionEnabled() { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetUsermodeHugepageCollapse() { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetResizeSizeClassMaxCapacityEnabled() { __builtin_trap() /* STUB: not implemented */; }

double TCMalloc_Internal_GetPeakSamplingHeapGrowthFraction() { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetPerCpuCachesEnabled() { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetGuardedSamplingInterval(int64_t v) { __builtin_trap() /* STUB: not implemented */; }

// update_lock guards changes via SetHeapSizeHardLimit.
ABSL_CONST_INIT static absl::base_internal::SpinLock update_lock(
    absl::base_internal::SCHEDULE_KERNEL_ONLY);

void TCMalloc_Internal_SetHeapSizeHardLimit(uint64_t value) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetHPAASubrelease(bool v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetReleasePartialAllocPagesEnabled(bool v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetUsermodeHugepageCollapse(bool v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetReleasePagesFromHugeRegionEnabled(bool v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetResizeSizeClassMaxCapacityEnabled(bool v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetMaxPerCpuCacheSize(int32_t v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetMaxTotalThreadCacheBytes(int64_t v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetPeakSamplingHeapGrowthFraction(double v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetPerCpuCachesEnabled(bool v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetPerCpuCachesEnabledNoBuildRequirement(bool v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetProfileSamplingInterval(int64_t v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_GetHugePageFillerSkipSubreleaseShortInterval(
    absl::Duration* v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetHugePageFillerSkipSubreleaseShortInterval(
    absl::Duration v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_GetHugePageFillerSkipSubreleaseLongInterval(
    absl::Duration* v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetHugePageFillerSkipSubreleaseLongInterval(
    absl::Duration v) { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetPerCpuCachesDynamicSlabEnabled() { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetPerCpuCachesDynamicSlabEnabled(bool v) { __builtin_trap() /* STUB: not implemented */; }


uint8_t TCMalloc_Internal_GetMinHotAccessHint() { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetMinHotAccessHint(uint8_t v) { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetBackSmallAllocations() { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetBackSmallAllocations(bool v) { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetBackSizeThresholdBytes(int32_t v) { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetEnableUnfilteredCollapse() { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetEnableUnfilteredCollapse(bool v) { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetHugeRegionAdaptiveReleaseEnabled() { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetHugeRegionAdaptiveReleaseEnabled(bool v) { __builtin_trap() /* STUB: not implemented */; }

bool TCMalloc_Internal_GetReleaseMaxColdPages() { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetReleaseMaxColdPages(bool v) { __builtin_trap() /* STUB: not implemented */; }

}  // extern "C"

GOOGLE_MALLOC_SECTION_END
