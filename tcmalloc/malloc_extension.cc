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

#include "tcmalloc/malloc_extension.h"

#include <assert.h>
#include <string.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <utility>

#include "absl/base/attributes.h"
#include "absl/base/call_once.h"
#include "absl/base/internal/low_level_alloc.h"
#include "absl/functional/function_ref.h"
#include "absl/strings/string_view.h"
#include "absl/time/time.h"
#include "absl/types/optional.h"
#include "absl/types/span.h"
#include "tcmalloc/internal_malloc_extension.h"

#if (defined(ABSL_HAVE_ADDRESS_SANITIZER) ||   \
     defined(ABSL_HAVE_MEMORY_SANITIZER) ||    \
     defined(ABSL_HAVE_THREAD_SANITIZER) ||    \
     defined(ABSL_HAVE_HWADDRESS_SANITIZER) || \
     defined(ABSL_HAVE_DATAFLOW_SANITIZER) ||  \
     defined(ABSL_HAVE_LEAK_SANITIZER))
#define TCMALLOC_UNDER_SANITIZERS 1
static constexpr size_t kTerabyte = (size_t)(1ULL << 40);

#include <sanitizer/allocator_interface.h>

#if defined(ABSL_HAVE_ADDRESS_SANITIZER)
static size_t SanitizerVirtualMemoryOverhead() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerMemoryUsageMultiplier() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerStackSizeMultiplier() { __builtin_trap() /* STUB: not implemented */; }
#endif

#if defined(ABSL_HAVE_THREAD_SANITIZER)
static size_t SanitizerVirtualMemoryOverhead() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerMemoryUsageMultiplier() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerStackSizeMultiplier() { __builtin_trap() /* STUB: not implemented */; }
#endif

#if defined(ABSL_HAVE_MEMORY_SANITIZER)
#include <sanitizer/msan_interface.h>

static size_t SanitizerVirtualMemoryOverhead() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerMemoryUsageMultiplier() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerStackSizeMultiplier() { __builtin_trap() /* STUB: not implemented */; }
#endif

#if defined(ABSL_HAVE_HWADDRESS_SANITIZER)
static size_t SanitizerVirtualMemoryOverhead() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerMemoryUsageMultiplier() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerStackSizeMultiplier() { __builtin_trap() /* STUB: not implemented */; }
#endif

#if defined(ABSL_HAVE_DATAFLOW_SANITIZER)
#include <sanitizer/dfsan_interface.h>

static size_t SanitizerVirtualMemoryOverhead() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerMemoryUsageMultiplier() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerStackSizeMultiplier() { __builtin_trap() /* STUB: not implemented */; }
#endif

#if defined(ABSL_HAVE_LEAK_SANITIZER) &&     \
    !defined(ABSL_HAVE_ADDRESS_SANITIZER) && \
    !defined(ABSL_HAVE_HWADDRESS_SANITIZER)
static size_t SanitizerVirtualMemoryOverhead() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerMemoryUsageMultiplier() { __builtin_trap() /* STUB: not implemented */; }

static size_t SanitizerStackSizeMultiplier() { __builtin_trap() /* STUB: not implemented */; }
#endif

#else
#define TCMALLOC_UNDER_SANITIZERS 0
#endif

namespace tcmalloc {

MallocExtension::AllocationProfilingToken::AllocationProfilingToken(
    std::unique_ptr<tcmalloc_internal::AllocationProfilingTokenBase> impl)
    : impl_(std::move(impl)) { __builtin_trap() /* STUB: not implemented */; }

MallocExtension::AllocationProfilingToken::~AllocationProfilingToken() =
    default;

Profile MallocExtension::AllocationProfilingToken::Stop() && { __builtin_trap() /* STUB: not implemented */; }

Profile::Profile(std::unique_ptr<const tcmalloc_internal::ProfileBase> impl)
    : impl_(std::move(impl)) { __builtin_trap() /* STUB: not implemented */; }

Profile::~Profile() = default;

void Profile::Iterate(absl::FunctionRef<void(const Sample&)> f) const { __builtin_trap() /* STUB: not implemented */; }

ProfileType Profile::Type() const { __builtin_trap() /* STUB: not implemented */; }

std::optional<absl::Time> Profile::StartTime() const { __builtin_trap() /* STUB: not implemented */; }

absl::Duration Profile::Duration() const { __builtin_trap() /* STUB: not implemented */; }

AddressRegion::~AddressRegion() = default;

size_t AddressRegionFactory::GetStats(absl::Span<char> buffer) { __builtin_trap() /* STUB: not implemented */; }

size_t AddressRegionFactory::GetStatsInPbtxt(absl::Span<char> buffer) { __builtin_trap() /* STUB: not implemented */; }

static std::atomic<size_t> address_region_factory_internal_bytes_allocated(0);

size_t AddressRegionFactory::InternalBytesAllocated() { __builtin_trap() /* STUB: not implemented */; }

void* AddressRegionFactory::MallocInternal(size_t size) { __builtin_trap() /* STUB: not implemented */; }

#if !ABSL_HAVE_ATTRIBUTE_WEAK || defined(__APPLE__) || defined(__EMSCRIPTEN__)
#define ABSL_INTERNAL_HAVE_WEAK_MALLOCEXTENSION_STUBS 0
#else
#define ABSL_INTERNAL_HAVE_WEAK_MALLOCEXTENSION_STUBS 1
#endif

std::string MallocExtension::GetStats() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::ReleaseMemoryToSystem(size_t num_bytes) { __builtin_trap() /* STUB: not implemented */; }

AddressRegionFactory* MallocExtension::GetRegionFactory() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetRegionFactory(AddressRegionFactory* factory) { __builtin_trap() /* STUB: not implemented */; }

Profile MallocExtension::SnapshotCurrent(tcmalloc::ProfileType type) { __builtin_trap() /* STUB: not implemented */; }

MallocExtension::AllocationProfilingToken
MallocExtension::StartAllocationProfiling() { __builtin_trap() /* STUB: not implemented */; }

MallocExtension::AllocationProfilingToken
MallocExtension::StartLifetimeProfiling() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::MarkThreadIdle() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::MarkThreadBusy() { __builtin_trap() /* STUB: not implemented */; }

size_t MallocExtension::GetMemoryLimit(LimitKind limit_kind) { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetMemoryLimit(const size_t limit, LimitKind limit_kind) { __builtin_trap() /* STUB: not implemented */; }

int64_t MallocExtension::GetProfileSamplingInterval() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetProfileSamplingInterval(int64_t interval) { __builtin_trap() /* STUB: not implemented */; }

int64_t MallocExtension::GetGuardedSamplingInterval() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetGuardedSamplingInterval(int64_t interval) { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::ActivateGuardedSampling() { __builtin_trap() /* STUB: not implemented */; }

bool MallocExtension::PerCpuCachesActive() { __builtin_trap() /* STUB: not implemented */; }

int32_t MallocExtension::GetMaxPerCpuCacheSize() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetMaxPerCpuCacheSize(int32_t value) { __builtin_trap() /* STUB: not implemented */; }

int64_t MallocExtension::GetMaxTotalThreadCacheBytes() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetMaxTotalThreadCacheBytes(int64_t value) { __builtin_trap() /* STUB: not implemented */; }

bool MallocExtension::GetBackgroundProcessActionsEnabled() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetBackgroundProcessActionsEnabled(bool value) { __builtin_trap() /* STUB: not implemented */; }

absl::Duration MallocExtension::GetBackgroundProcessSleepInterval() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetBackgroundProcessSleepInterval(absl::Duration value) { __builtin_trap() /* STUB: not implemented */; }

absl::Duration MallocExtension::GetSkipSubreleaseShortInterval() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetSkipSubreleaseShortInterval(absl::Duration value) { __builtin_trap() /* STUB: not implemented */; }

absl::Duration MallocExtension::GetSkipSubreleaseLongInterval() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetSkipSubreleaseLongInterval(absl::Duration value) { __builtin_trap() /* STUB: not implemented */; }

std::optional<size_t> MallocExtension::GetNumericProperty(
    absl::string_view property) { __builtin_trap() /* STUB: not implemented */; }

size_t MallocExtension::GetEstimatedAllocatedSize(size_t size) { __builtin_trap() /* STUB: not implemented */; }

std::optional<size_t> MallocExtension::GetAllocatedSize(const void* p) { __builtin_trap() /* STUB: not implemented */; }

MallocExtension::Ownership MallocExtension::GetOwnership(const void* p) { __builtin_trap() /* STUB: not implemented */; }

MallocExtension::PropertyMap MallocExtension::GetProperties() { __builtin_trap() /* STUB: not implemented */; }

size_t MallocExtension::ReleaseCpuMemory(int cpu) { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::ProcessBackgroundActions() { __builtin_trap() /* STUB: not implemented */; }

bool MallocExtension::NeedsProcessBackgroundActions() { __builtin_trap() /* STUB: not implemented */; }

MallocExtension::BytesPerSecond MallocExtension::GetBackgroundReleaseRate() { __builtin_trap() /* STUB: not implemented */; }

void MallocExtension::SetBackgroundReleaseRate(BytesPerSecond rate) { __builtin_trap() /* STUB: not implemented */; }

}  // namespace tcmalloc

// Default implementation just returns size. The expectation is that
// the linked-in malloc implementation might provide an override of
// this weak function with a better implementation.
ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE size_t nallocx(size_t size,
                                                           int) noexcept { __builtin_trap() /* STUB: not implemented */; }

// Default implementation just frees memory.  The expectation is that the
// linked-in malloc implementation may provide an override with an
// implementation that uses this optimization.
ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE void sdallocx(void* ptr, size_t,
                                                          int) noexcept { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE void free_sized(void* ptr, size_t)
    TCMALLOC_FREE_SIZED_NOEXCEPT { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE void free_aligned_sized(
    void* ptr, size_t, size_t) TCMALLOC_FREE_SIZED_NOEXCEPT { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE tcmalloc::sized_ptr_t
__size_returning_new(size_t size) { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE tcmalloc::sized_ptr_t
__size_returning_new_hot_cold(size_t size, __hot_cold_t) { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE tcmalloc::sized_ptr_t
tcmalloc_size_returning_operator_new_nothrow(size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE tcmalloc::sized_ptr_t
tcmalloc_size_returning_operator_new_hot_cold_nothrow(size_t size,
                                                      __hot_cold_t) noexcept { __builtin_trap() /* STUB: not implemented */; }

#if defined(_LIBCPP_VERSION) && defined(__cpp_aligned_new)

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE tcmalloc::sized_ptr_t
__size_returning_new_aligned(size_t size, std::align_val_t alignment) { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE tcmalloc::sized_ptr_t
tcmalloc_size_returning_operator_new_aligned_nothrow(
    size_t size, std::align_val_t alignment) noexcept { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE tcmalloc::sized_ptr_t
__size_returning_new_aligned_hot_cold(size_t size, std::align_val_t alignment,
                                      __hot_cold_t) { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK ABSL_ATTRIBUTE_NOINLINE tcmalloc::sized_ptr_t
tcmalloc_size_returning_operator_new_aligned_hot_cold_nothrow(
    size_t size, std::align_val_t alignment, __hot_cold_t) noexcept { __builtin_trap() /* STUB: not implemented */; }

#endif  // _LIBCPP_VERSION && __cpp_aligned_new

ABSL_ATTRIBUTE_WEAK void* operator new(size_t size,
                                       tcmalloc::hot_cold_t) noexcept(false) { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK void* operator new(size_t size, const std::nothrow_t&,
                                       tcmalloc::hot_cold_t) noexcept { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK void* operator new[](size_t size,
                                         tcmalloc::hot_cold_t) noexcept(false) { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK void* operator new[](size_t size, const std::nothrow_t&,
                                         tcmalloc::hot_cold_t) noexcept { __builtin_trap() /* STUB: not implemented */; }

#ifdef __cpp_aligned_new
ABSL_ATTRIBUTE_WEAK void* operator new(size_t size, std::align_val_t alignment,
                                       tcmalloc::hot_cold_t) noexcept(false) { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK void* operator new(size_t size, std::align_val_t alignment,
                                       const std::nothrow_t&,
                                       tcmalloc::hot_cold_t) noexcept { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK void* operator new[](size_t size,
                                         std::align_val_t alignment,
                                         tcmalloc::hot_cold_t) noexcept(false) { __builtin_trap() /* STUB: not implemented */; }

ABSL_ATTRIBUTE_WEAK void* operator new[](size_t size,
                                         std::align_val_t alignment,
                                         const std::nothrow_t&,
                                         tcmalloc::hot_cold_t) noexcept { __builtin_trap() /* STUB: not implemented */; }
#endif  // __cpp_aligned_new
