// Copyright 2021 The TCMalloc Authors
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

#include "tcmalloc/internal/profile_builder.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

#include "absl/base/casts.h"
#include "absl/base/optimization.h"
#include "absl/container/flat_hash_map.h"
#include "absl/hash/hash.h"
#include "absl/status/statusor.h"
#include "absl/strings/match.h"
#include "absl/strings/str_cat.h"
#include "absl/time/time.h"
#include "absl/types/span.h"
#include "tcmalloc/internal/pageflags.h"
#include "tcmalloc/malloc_extension.h"

#if defined(__linux__)
#include <elf.h>
#include <link.h>
#endif  // defined(__linux__)
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <utility>

#include "tcmalloc/internal/profile.pb.h"
#include "absl/base/attributes.h"
#include "absl/base/macros.h"
#include "absl/status/status.h"
#include "absl/strings/escaping.h"
#include "absl/strings/string_view.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/residency.h"

namespace tcmalloc {
namespace tcmalloc_internal {
namespace {

#if defined(__linux__)
// Returns the Phdr of the first segment of the given type.
const ElfW(Phdr) *
    GetFirstSegment(const dl_phdr_info* const info, const int segment_type) { __builtin_trap() /* STUB: not implemented */; }

// Return DT_SONAME for the given image.  If there is no PT_DYNAMIC or if
// PT_DYNAMIC does not contain DT_SONAME, return nullptr.
static const char* GetSoName(const dl_phdr_info* const info) { __builtin_trap() /* STUB: not implemented */; }
#endif  // defined(__linux__)

struct SampleMergedData {
  int64_t count = 0;
  int64_t sum = 0;
  std::optional<size_t> resident_size;
  std::optional<size_t> swapped_size;
  std::optional<size_t> stale_size;
  std::optional<size_t> locked_size;
  std::optional<uint64_t> stale_scan_period;
};

// The equality and hash methods of Profile::Sample only use a subset of its
// member fields.
struct SampleEqWithSubFields {
  bool operator()(const Profile::Sample& a, const Profile::Sample& b) const { __builtin_trap() /* STUB: not implemented */; }
};

struct SampleHashWithSubFields {
  size_t operator()(const Profile::Sample& s) const { __builtin_trap() /* STUB: not implemented */; }
};

using SampleMergedMap =
    absl::flat_hash_map<tcmalloc::Profile::Sample, SampleMergedData,
                        SampleHashWithSubFields, SampleEqWithSubFields>;

SampleMergedMap MergeProfileSamplesAndMaybeGetResidencyInfo(
    const tcmalloc::Profile& profile, PageFlagsBase* pageflags,
    Residency* residency) { __builtin_trap() /* STUB: not implemented */; }

}  // namespace

#if defined(__linux__)
// Extracts the linker provided build ID from the PT_NOTE segment found in info.
//
// On failure, returns an empty string.
std::string GetBuildId(const dl_phdr_info* const info) { __builtin_trap() /* STUB: not implemented */; }
#endif  // defined(__linux__)

ABSL_CONST_INIT const absl::string_view kProfileDropFrames =
    // POSIX entry points.
    "calloc|"
    "cfree|"
    "malloc|"
    "free|"
    "memalign|"
    "do_memalign|"
    "(__)?posix_memalign|"
    "pvalloc|"
    "valloc|"
    "realloc|"
    "aligned_alloc|"
    "sdallocx|"

    // TCMalloc.
    "tcmalloc::.*|"
    "TCMallocInternalCalloc|"
    "TCMallocInternalCfree|"
    "TCMallocInternalMalloc|"
    "TCMallocInternalFree|"
    "TCMallocInternalMemalign|"
    "TCMallocInternalAlignedAlloc|"
    "TCMallocInternalPosixMemalign|"
    "TCMallocInternalPvalloc|"
    "TCMallocInternalValloc|"
    "TCMallocInternalRealloc|"
    "TCMallocInternal(SizeReturning)?New(Array)?(Aligned)?(Nothrow)?|"
    "TCMallocInternalDelete(Array)?(Sized)?(Aligned)?(Nothrow)?|"
    "TCMallocInternalSdallocx|"
    "(tcmalloc_)?size_returning_operator_new(_hot_cold)?(_nothrow)?|"

    // Lifetime (deallocation) profiler routines.
    ".*deallocationz::DeallocationProfiler.*|"

    // libstdc++ memory allocation routines
    "__gnu_cxx::new_allocator::allocate|"
    "__gnu_cxx::new_allocator::deallocate|"
    "__malloc_alloc_template::allocate|"
    "std::__new_allocator::allocate|"
    "std::__new_allocator::deallocate|"
    "_M_allocate|"

    // libc++ memory allocation routines
    "std::__(u|1)::__libcpp_allocate|"
    "std::__(u|1)::__libcpp_deallocate|"
    "std::__(u|1)::__libcpp_operator_new|"
    "std::__(u|1)::__libcpp_operator_delete|"
    "std::__(u|1)::allocator::allocate|"
    "std::__(u|1)::allocator::deallocate|"
    "std::__(u|1)::allocator_traits::allocate|"
    "std::__(u|1)::allocator_traits::deallocate|"
    "std::__(u|1)::__builtin_new_allocator::__allocate_bytes|"
    "std::__(u|1)::__do_deallocate_handle_size|"
    "std::__(u|1)::__allocate_at_least|"
    "std::__(u|1)::__allocation_guard::(~)?__allocation_guard|"
    "std::__(u|1)::__split_buffer::(~)?__split_buffer|"

    // Allocation functions renamed by LLVM heap partitioning.
    "__alloc_token.*|"

    // Other misc. memory allocation routines
    "(::)?do_malloc_pages|"
    "(::)?do_realloc|"
    "__builtin_(vec_)?delete|"
    "__builtin_(vec_)?new|"
    "__libc_calloc|"
    "__libc_malloc|"
    "__libc_memalign|"
    "__libc_realloc|"
    "__size_returning_new|"
    "__size_returning_new_hot_cold|"
    "__size_returning_new_aligned|"
    "__size_returning_new_aligned_hot_cold|"
    "slow_alloc|"
    "fast_alloc|"
    "AllocSmall|"
    "operator new|"
    "operator delete";

ProfileBuilder::ProfileBuilder()
    : profile_(std::make_unique<perftools::profiles::Profile>()) { __builtin_trap() /* STUB: not implemented */; }

int ProfileBuilder::InternString(absl::string_view sv) { __builtin_trap() /* STUB: not implemented */; }

int ProfileBuilder::InternLocation(const void* ptr) { __builtin_trap() /* STUB: not implemented */; }

void ProfileBuilder::InternCallstack(absl::Span<const void* const> stack,
                                     perftools::profiles::Sample& sample) { __builtin_trap() /* STUB: not implemented */; }

void ProfileBuilder::AddCurrentMappings() { __builtin_trap() /* STUB: not implemented */; }

int ProfileBuilder::AddMapping(uintptr_t memory_start, uintptr_t memory_limit,
                               uintptr_t file_offset,
                               absl::string_view filename,
                               absl::string_view build_id) { __builtin_trap() /* STUB: not implemented */; }

static void AddCommonSampleTags(const tcmalloc::Profile::Sample& entry,
                                perftools::profiles::Sample& sample,
                                ProfileBuilder& builder) { __builtin_trap() /* STUB: not implemented */; }

static absl::Status MakeLifetimeProfileProto(const tcmalloc::Profile& profile,
                                             ProfileBuilder* builder) { __builtin_trap() /* STUB: not implemented */; }

std::unique_ptr<perftools::profiles::Profile> ProfileBuilder::Finalize() && { __builtin_trap() /* STUB: not implemented */; }

absl::StatusOr<std::unique_ptr<perftools::profiles::Profile>> MakeProfileProto(
    const ::tcmalloc::Profile& profile, PageFlagsBase* pageflags,
    Residency* residency) { __builtin_trap() /* STUB: not implemented */; }

absl::Status ProfileBuilder::SetDocURL(absl::string_view url) { __builtin_trap() /* STUB: not implemented */; }

absl::StatusOr<std::unique_ptr<perftools::profiles::Profile>> MakeProfileProto(
    const ::tcmalloc::Profile& profile) { __builtin_trap() /* STUB: not implemented */; }

}  // namespace tcmalloc_internal
}  // namespace tcmalloc
