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
//
// tcmalloc is a fast malloc implementation.  See
// https://github.com/google/tcmalloc/tree/master/docs/design.md for a high-level description of
// how this malloc works.
//
// SYNCHRONIZATION
//  1. The thread-/cpu-specific lists are accessed without acquiring any locks.
//     This is safe because each such list is only accessed by one thread/cpu at
//     a time.
//  2. We have a lock per central free-list, and hold it while manipulating
//     the central free list for a particular size.
//  3. The central page allocator is protected by "pageheap_lock".
//  4. The pagemap (which maps from page-number to descriptor),
//     can be read without holding any locks, and written while holding
//     the "pageheap_lock".
//
//     This multi-threaded access to the pagemap is safe for fairly
//     subtle reasons.  We basically assume that when an object X is
//     allocated by thread A and deallocated by thread B, there must
//     have been appropriate synchronization in the handoff of object
//     X from thread A to thread B.
//
// PAGEMAP
// -------
// Page map contains a mapping from page id to Span.
//
// If Span s occupies pages [p..q],
//      pagemap[p] == s
//      pagemap[q] == s
//      pagemap[p+1..q-1] are undefined
//      pagemap[p-1] and pagemap[q+1] are defined:
//         NULL if the corresponding page is not yet in the address space.
//         Otherwise it points to a Span.  This span may be free
//         or allocated.  If free, it is in one of pageheap's freelist.

#include "tcmalloc/tcmalloc.h"

#include <errno.h>
#include <sched.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "absl/base/attributes.h"
#include "absl/base/casts.h"
#include "absl/base/const_init.h"
#include "absl/base/internal/spinlock.h"
#include "absl/base/optimization.h"
#include "absl/base/thread_annotations.h"
#include "absl/debugging/stacktrace.h"
#include "absl/numeric/bits.h"
#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/strings/resize_and_overwrite.h"
#include "absl/strings/str_cat.h"
#include "absl/strings/str_format.h"
#include "absl/strings/string_view.h"
#include "absl/time/clock.h"
#include "absl/types/span.h"
#include "tcmalloc/alloc_at_least.h"
#include "tcmalloc/allocation_sample.h"
#include "tcmalloc/allocation_sampling.h"
#include "tcmalloc/common.h"
#include "tcmalloc/cpu_cache.h"
#include "tcmalloc/deallocation_profiler.h"
#include "tcmalloc/error_reporting.h"
#include "tcmalloc/experiment.h"
#include "tcmalloc/global_stats.h"
#include "tcmalloc/guarded_allocations.h"
#include "tcmalloc/guarded_page_allocator.h"
#include "tcmalloc/internal/allocation_guard.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/memory_tag.h"
#include "tcmalloc/internal/optimization.h"
#include "tcmalloc/internal/overflow.h"
#include "tcmalloc/internal/page_size.h"
#include "tcmalloc/internal/percpu.h"
#include "tcmalloc/internal/sampled_allocation.h"
#include "tcmalloc/internal/system_allocator.h"
#include "tcmalloc/internal_malloc_extension.h"
#include "tcmalloc/malloc_extension.h"
#include "tcmalloc/malloc_hook.h"
#include "tcmalloc/malloc_tracing_extension.h"
#include "tcmalloc/metadata_object_allocator.h"
#include "tcmalloc/page_allocator.h"
#include "tcmalloc/page_allocator_interface.h"
#include "tcmalloc/pagemap.h"
#include "tcmalloc/pages.h"
#include "tcmalloc/parameters.h"
#include "tcmalloc/sampler.h"
#include "tcmalloc/segv_handler.h"
#include "tcmalloc/span.h"
#include "tcmalloc/stack_trace_table.h"
#include "tcmalloc/static_vars.h"
#include "tcmalloc/stats.h"
#include "tcmalloc/tcmalloc_policy.h"
#include "tcmalloc/thread_cache.h"
#include "tcmalloc/transfer_cache.h"

#if defined(TCMALLOC_HAVE_STRUCT_MALLINFO) || \
    defined(TCMALLOC_HAVE_STRUCT_MALLINFO2)
#include <malloc.h>
#endif

#if !defined(__x86_64__) && !defined(__aarch64__) && !defined(__riscv)
#error "Unsupported architecture."
#endif

#if defined(__ANDROID__) || defined(__APPLE__) || defined(__ros__) ||   \
    defined(_WIN32) || defined(__asmjs__) || defined(__EMSCRIPTEN__) || \
    defined(__Fuchsia__) || defined(__wasi__)
#error "Unsupported platform."
#endif

#ifndef __linux__
#error "Unsupported platform."
#endif

#ifndef ABSL_IS_LITTLE_ENDIAN
#error "TCMalloc only supports little endian architectures"
#endif

#if ABSL_HAVE_CPP_ATTRIBUTE(clang::always_inline)
// Supported since Clang 15
#define TCMALLOC_ALWAYS_INLINE_CALL [[clang::always_inline]]
#else
#define TCMALLOC_ALWAYS_INLINE_CALL
#endif

// We use this before out-of-line calls to slow paths so that compiler
// does not emit long conditional jump on the fast path.
//
// Without this compiler used to emit such jump for new sampling slow path:
//
// 0000000000516300 <TCMallocInternalNew>:
//   ...
//   51631b: 64 48 29 04 25 d0 fc ff ff    subq    %rax, %fs:-0x330
//   516324: 0f 82 b6 44 00 00             jb      0x51a7e0 <sampling slow path>
//   ...
//
// With this compiler emits a short jump on for the new new sampling slow path:
//
// 00000000005164c0 <TCMallocInternalNew>:
//   ...
//   5164db: 64 48 29 04 25 d0 fc ff ff    subq    %rax, %fs:-0x330
//   5164e4: 72 6c                         jb      0x516552 <_Znwm+0x92>
//   ...
//   ...
//   ...
//   516552: e9 e9 44 00 00                jmp     0x51aa40 <sampling slow path>
//
// The corresponding llvm issue:
// https://github.com/llvm/llvm-project/issues/80107
#define SLOW_PATH_BARRIER() asm("")

GOOGLE_MALLOC_SECTION_BEGIN
namespace tcmalloc { __builtin_trap() /* STUB: not implemented */; }  // namespace tcmalloc

using tcmalloc::TokenId;
using tcmalloc::tcmalloc_internal::CppPolicy;
#ifdef TCMALLOC_HAVE_STRUCT_MALLINFO
using tcmalloc::tcmalloc_internal::do_mallinfo;
#endif
#ifdef TCMALLOC_HAVE_STRUCT_MALLINFO2
using tcmalloc::tcmalloc_internal::do_mallinfo2;
#endif
using tcmalloc::tcmalloc_internal::do_malloc_stats;
using tcmalloc::tcmalloc_internal::do_malloc_trim;
using tcmalloc::tcmalloc_internal::do_mallopt;
using tcmalloc::tcmalloc_internal::GetThreadSampler;
using tcmalloc::tcmalloc_internal::kBadDeallocationHighMask;
using tcmalloc::tcmalloc_internal::MallocPolicy;
using tcmalloc::tcmalloc_internal::ReportCorruptedFree;
using tcmalloc::tcmalloc_internal::tc_globals;
using tcmalloc::tcmalloc_internal::UsePerCpuCache;

namespace tcmalloc {
namespace tcmalloc_internal {

template <typename Policy>
ABSL_ATTRIBUTE_NOINLINE static typename Policy::pointer_type
alloc_small_sampled_hooks_or_perthread(size_t size, size_t size_class,
                                       Policy policy, size_t weight) { __builtin_trap() /* STUB: not implemented */; }

// Slow path implementation.
// This function is used by `fast_alloc` if the allocation requires page sized
// allocations or some complex logic is required such as initialization,
// invoking new/delete hooks, sampling, etc.
//
// TODO(b/130771275):  This function is marked as static, rather than appearing
// in the anonymous namespace, to workaround incomplete heapz filtering.
template <typename Policy>
ABSL_ATTRIBUTE_NOINLINE static
    typename Policy::pointer_type slow_alloc_small(size_t size,
                                                   uint32_t size_class,
                                                   Policy policy) { __builtin_trap() /* STUB: not implemented */; }

template <typename Policy>
ABSL_ATTRIBUTE_NOINLINE static typename Policy::pointer_type slow_alloc_large(
    size_t size, Policy policy) { __builtin_trap() /* STUB: not implemented */; }

template <typename Policy, typename Pointer = typename Policy::pointer_type>
static inline Pointer ABSL_ATTRIBUTE_ALWAYS_INLINE fast_alloc(size_t size,
                                                              Policy policy) { __builtin_trap() /* STUB: not implemented */; }

}  // namespace tcmalloc_internal
}  // namespace tcmalloc

extern "C" void MallocHook_HooksChanged() { __builtin_trap() /* STUB: not implemented */; }

using tcmalloc::tcmalloc_internal::GetOwnership;
using tcmalloc::tcmalloc_internal::GetSize;

extern "C" size_t TCMalloc_Internal_GetAllocatedSize(const void* ptr) { __builtin_trap() /* STUB: not implemented */; }

extern "C" size_t TCMalloc_Internal_GetEstimatedAllocatedSize(size_t size) { __builtin_trap() /* STUB: not implemented */; }

extern "C" void TCMalloc_Internal_MarkThreadBusy() { __builtin_trap() /* STUB: not implemented */; }

#ifndef TCMALLOC_INTERNAL_METHODS_ONLY
extern "C" size_t MallocExtension_Internal_GetAllocatedSize(const void* ptr) { __builtin_trap() /* STUB: not implemented */; }

extern "C" size_t MallocExtension_Internal_GetEstimatedAllocatedSize(
    size_t size) { __builtin_trap() /* STUB: not implemented */; }

extern "C" void MallocExtension_Internal_MarkThreadBusy() { __builtin_trap() /* STUB: not implemented */; }
#endif  // !TCMALLOC_INTERNAL_METHODS_ONLY

absl::StatusOr<tcmalloc::malloc_tracing_extension::AllocatedAddressRanges>
MallocTracingExtension_Internal_GetAllocatedAddressRanges() { __builtin_trap() /* STUB: not implemented */; }

tcmalloc::tcmalloc_internal::MadvisePreference TCMalloc_Internal_GetMadvise() { __builtin_trap() /* STUB: not implemented */; }

void TCMalloc_Internal_SetMadvise(
    tcmalloc::tcmalloc_internal::MadvisePreference v) { __builtin_trap() /* STUB: not implemented */; }

//-------------------------------------------------------------------
// Exported routines
//-------------------------------------------------------------------

using tcmalloc::tcmalloc_internal::BytesToLengthCeil;
using tcmalloc::tcmalloc_internal::CorrectAlignment;
using tcmalloc::tcmalloc_internal::CorrectSize;
using tcmalloc::tcmalloc_internal::do_free;
using tcmalloc::tcmalloc_internal::do_free_with_size;
using tcmalloc::tcmalloc_internal::GetPageSize;
using tcmalloc::tcmalloc_internal::GetSizeAndSampled;
using tcmalloc::tcmalloc_internal::kMaxSize;
using tcmalloc::tcmalloc_internal::MultiplyOverflow;

// depends on TCMALLOC_HAVE_STRUCT_MALLINFO, so needs to come after that.
#ifndef TCMALLOC_INTERNAL_METHODS_ONLY
#include "tcmalloc/libc_override.h"
#else
#define TCMALLOC_ALIAS(tc_fn) \
  __attribute__((alias(#tc_fn), visibility("default")))
#endif  //  !TCMALLOC_INTERNAL_METHODS_ONLY

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalMalloc(
    size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalNew(size_t size) { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalNewNothrow(
    size_t size, const std::nothrow_t&) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED __sized_ptr_t
TCMallocInternalSizeReturningNew(size_t size) { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED __sized_ptr_t
TCMallocInternalSizeReturningNewAligned(size_t size,
                                        std::align_val_t alignment) { __builtin_trap() /* STUB: not implemented */; }

#ifndef TCMALLOC_INTERNAL_METHODS_ONLY
// Below we provide 'strong' implementations for size returning operator new
// operations. This is an early implementation of P0901. In the future:
// - libc++ implements a customized `__allocate_at_least()` which calls
//   `__size_returning_new(...)`
// - libc++ provides a weak default `__size_returning_new(...)` which is
//   implemented in terms of `{::operator new(...), n}`
// - tcmalloc provides strong implementations of `__size_returning_new`

extern "C" ABSL_CACHELINE_ALIGNED ABSL_ATTRIBUTE_SECTION(google_malloc)
__sized_ptr_t __size_returning_new(size_t size)
    TCMALLOC_ALIAS(TCMallocInternalSizeReturningNew);

extern "C" ABSL_CACHELINE_ALIGNED ABSL_ATTRIBUTE_SECTION(google_malloc)
__sized_ptr_t __size_returning_new_aligned(size_t size,
                                           std::align_val_t alignment)
    TCMALLOC_ALIAS(TCMallocInternalSizeReturningNewAligned);

extern "C" ABSL_CACHELINE_ALIGNED ABSL_ATTRIBUTE_SECTION(google_malloc)
__sized_ptr_t __size_returning_new_hot_cold(size_t size,
                                            __hot_cold_t hot_cold) { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED ABSL_ATTRIBUTE_SECTION(google_malloc)
__sized_ptr_t __size_returning_new_aligned_hot_cold(size_t size,
                                                    std::align_val_t alignment,
                                                    __hot_cold_t hot_cold) { __builtin_trap() /* STUB: not implemented */; }
#endif  // !TCMALLOC_INTERNAL_METHODS_ONLY

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalMemalign(
    size_t align, size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalNewAligned(
    size_t size, std::align_val_t alignment) { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalNewAlignedNothrow(
    size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalNewHotCold(
    size_t size, tcmalloc::hot_cold_t hot_cold) { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalNewAlignedHotCold(
    size_t size, std::align_val_t alignment, tcmalloc::hot_cold_t hot_cold) { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalNewHotColdNothrow(
    size_t size, const std::nothrow_t&,
    tcmalloc::hot_cold_t hot_cold) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void*
TCMallocInternalNewAlignedHotColdNothrow(
    size_t size, std::align_val_t alignment, const std::nothrow_t&,
    tcmalloc::hot_cold_t hot_cold) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalCalloc(
    size_t n, size_t elem_size) noexcept { __builtin_trap() /* STUB: not implemented */; }

static inline ABSL_ATTRIBUTE_ALWAYS_INLINE void* do_realloc(void* old_ptr,
                                                            size_t new_size,
                                                            TokenId token_id) { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalRealloc(
    void* ptr, size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalReallocArray(
    void* ptr, size_t n, size_t elem_size) noexcept { __builtin_trap() /* STUB: not implemented */; }

#ifndef TCMALLOC_INTERNAL_METHODS_ONLY
extern "C" ABSL_CACHELINE_ALIGNED ABSL_ATTRIBUTE_SECTION(google_malloc)
__sized_ptr_t tcmalloc_size_returning_operator_new_nothrow(
    size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED ABSL_ATTRIBUTE_SECTION(google_malloc)
__sized_ptr_t tcmalloc_size_returning_operator_new_aligned_nothrow(
    size_t size, std::align_val_t alignment) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED ABSL_ATTRIBUTE_SECTION(google_malloc)
__sized_ptr_t tcmalloc_size_returning_operator_new_hot_cold_nothrow(
    size_t size, __hot_cold_t hot_cold) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED ABSL_ATTRIBUTE_SECTION(google_malloc)
__sized_ptr_t tcmalloc_size_returning_operator_new_aligned_hot_cold_nothrow(
    size_t size, std::align_val_t alignment, __hot_cold_t hot_cold) noexcept { __builtin_trap() /* STUB: not implemented */; }
#endif  // !TCMALLOC_INTERNAL_METHODS_ONLY

extern "C" ABSL_CACHELINE_ALIGNED void TCMallocInternalFree(
    void* ptr) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void TCMallocInternalFreeSized(
    void* ptr, size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void TCMallocInternalFreeAlignedSized(
    void* ptr, size_t align, size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" void TCMallocInternalCfree(void* ptr) noexcept
    TCMALLOC_ALIAS(TCMallocInternalFree);

extern "C" ABSL_CACHELINE_ALIGNED void TCMallocInternalSdallocx(
    void* ptr, size_t size, int flags) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" void TCMallocInternalDelete(void* p) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" void TCMallocInternalDeleteAligned(
    void* p, std::align_val_t alignment) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void TCMallocInternalDeleteSized(
    void* p, size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void TCMallocInternalDeleteSizedAligned(
    void* p, size_t t, std::align_val_t alignment) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" void TCMallocInternalDeleteArraySized(void* p, size_t size) noexcept
    TCMALLOC_ALIAS(TCMallocInternalDeleteSized);

extern "C" void TCMallocInternalDeleteArraySizedAligned(
    void* p, size_t t, std::align_val_t alignment) noexcept
    TCMALLOC_ALIAS(TCMallocInternalDeleteSizedAligned);

// Standard C++ library implementations define and use this
// (via ::operator delete(ptr, nothrow)).
// But it's really the same as normal delete, so we just do the same thing.
extern "C" void TCMallocInternalDeleteNothrow(void* p,
                                              const std::nothrow_t&) noexcept
    TCMALLOC_ALIAS(TCMallocInternalDelete);

extern "C" void TCMallocInternalDeleteAlignedNothrow(
    void* p, std::align_val_t alignment, const std::nothrow_t&) noexcept
    TCMALLOC_ALIAS(TCMallocInternalDeleteAligned);

extern "C" void* TCMallocInternalNewArray(size_t size)
    TCMALLOC_ALIAS(TCMallocInternalNew);

extern "C" void* TCMallocInternalNewArrayAligned(size_t size,
                                                 std::align_val_t alignment)
    TCMALLOC_ALIAS(TCMallocInternalNewAligned);

extern "C" void* TCMallocInternalNewArrayNothrow(
    size_t size, const std::nothrow_t& nt) noexcept
    TCMALLOC_ALIAS(TCMallocInternalNewNothrow);

extern "C" void* TCMallocInternalNewArrayAlignedNothrow(
    size_t size, std::align_val_t alignment, const std::nothrow_t& nt) noexcept
    TCMALLOC_ALIAS(TCMallocInternalNewAlignedNothrow);

extern "C" void* TCMallocInternalNewArrayHotCold(size_t size,
                                                 tcmalloc::hot_cold_t hot_cold)
    TCMALLOC_ALIAS(TCMallocInternalNewHotCold);

extern "C" void* TCMallocInternalNewArrayAlignedHotCold(
    size_t size, std::align_val_t alignment, tcmalloc::hot_cold_t hot_cold)
    TCMALLOC_ALIAS(TCMallocInternalNewAlignedHotCold);

extern "C" void* TCMallocInternalNewArrayHotColdNothrow(
    size_t size, const std::nothrow_t& nt,
    tcmalloc::hot_cold_t hot_cold) noexcept
    TCMALLOC_ALIAS(TCMallocInternalNewHotColdNothrow);

extern "C" void* TCMallocInternalNewArrayAlignedHotColdNothrow(
    size_t size, std::align_val_t alignment, const std::nothrow_t& nt,
    tcmalloc::hot_cold_t hot_cold) noexcept
    TCMALLOC_ALIAS(TCMallocInternalNewAlignedHotColdNothrow);

extern "C" void TCMallocInternalDeleteArray(void* p) noexcept
    TCMALLOC_ALIAS(TCMallocInternalDelete);

extern "C" void TCMallocInternalDeleteArrayAligned(
    void* p, std::align_val_t alignment) noexcept
    TCMALLOC_ALIAS(TCMallocInternalDeleteAligned);

extern "C" void TCMallocInternalDeleteArrayNothrow(
    void* p, const std::nothrow_t& nt) noexcept
    TCMALLOC_ALIAS(TCMallocInternalDelete);

extern "C" void TCMallocInternalDeleteArrayAlignedNothrow(
    void* p, std::align_val_t alignment, const std::nothrow_t& nt) noexcept
    TCMALLOC_ALIAS(TCMallocInternalDeleteAligned);

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalAlignedAlloc(
    size_t align, size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED int TCMallocInternalPosixMemalign(
    void** result_ptr, size_t align, size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalValloc(
    size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED void* TCMallocInternalPvalloc(
    size_t size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" void TCMallocInternalMallocStats(void) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" int TCMallocInternalMallocTrim(size_t pad) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" int TCMallocInternalMallOpt(int cmd, int value) noexcept { __builtin_trap() /* STUB: not implemented */; }

#ifdef TCMALLOC_HAVE_STRUCT_MALLINFO
extern "C" struct mallinfo TCMallocInternalMallInfo(void) noexcept { __builtin_trap() /* STUB: not implemented */; }
#endif

#ifdef TCMALLOC_HAVE_STRUCT_MALLINFO2
extern "C" struct mallinfo2 TCMallocInternalMallInfo2(void) noexcept { __builtin_trap() /* STUB: not implemented */; }
#endif

extern "C" int TCMallocInternalMallocInfo(int opts ABSL_ATTRIBUTE_UNUSED,
                                          FILE* fp) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" size_t TCMallocInternalMallocSize(void* ptr) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED alloc_result_t
TCMallocInternalAllocAtLeast(size_t min_size) noexcept { __builtin_trap() /* STUB: not implemented */; }

extern "C" ABSL_CACHELINE_ALIGNED alloc_result_t
TCMallocInternalAlignedAllocAtLeast(size_t alignment,
                                    size_t min_size) noexcept { __builtin_trap() /* STUB: not implemented */; }

GOOGLE_MALLOC_SECTION_BEGIN
namespace tcmalloc { __builtin_trap() /* STUB: not implemented */; }  // namespace tcmalloc

#ifndef TCMALLOC_INTERNAL_METHODS_ONLY
ABSL_CACHELINE_ALIGNED void* operator new(
    size_t size, __hot_cold_t hot_cold) noexcept(false) { __builtin_trap() /* STUB: not implemented */; }

ABSL_CACHELINE_ALIGNED void* operator new(size_t size, const std::nothrow_t&,
                                          __hot_cold_t hot_cold) noexcept { __builtin_trap() /* STUB: not implemented */; }

ABSL_CACHELINE_ALIGNED void* operator new(
    size_t size, std::align_val_t align,
    __hot_cold_t hot_cold) noexcept(false) { __builtin_trap() /* STUB: not implemented */; }

ABSL_CACHELINE_ALIGNED void* operator new(size_t size, std::align_val_t align,
                                          const std::nothrow_t&,
                                          __hot_cold_t hot_cold) noexcept { __builtin_trap() /* STUB: not implemented */; }

ABSL_CACHELINE_ALIGNED void* operator new[](
    size_t size, __hot_cold_t hot_cold) noexcept(false) { __builtin_trap() /* STUB: not implemented */; }

ABSL_CACHELINE_ALIGNED void* operator new[](size_t size, const std::nothrow_t&,
                                            __hot_cold_t hot_cold) noexcept { __builtin_trap() /* STUB: not implemented */; }

ABSL_CACHELINE_ALIGNED void* operator new[](
    size_t size, std::align_val_t align,
    __hot_cold_t hot_cold) noexcept(false) { __builtin_trap() /* STUB: not implemented */; }

ABSL_CACHELINE_ALIGNED void* operator new[](size_t size, std::align_val_t align,
                                            const std::nothrow_t&,
                                            __hot_cold_t hot_cold) noexcept { __builtin_trap() /* STUB: not implemented */; }
#endif  // !TCMALLOC_INTERNAL_METHODS_ONLY

//
// Partitioned Variants for Clang's -fsanitize=alloc-token.
//
#define DEFINE_ALLOC_TOKEN_NEW(id)                                             \
  void* __alloc_token_##id##__Znwm(size_t size) {                              \
    return fast_alloc(size, CppPolicy().WithSecurityToken<TokenId{id}>());     \
  }                                                                            \
  void* __alloc_token_##id##__Znam(size_t)                                     \
      TCMALLOC_ALIAS(__alloc_token_##id##__Znwm);                              \
  void* __alloc_token_##id##__ZnwmRKSt9nothrow_t(                              \
      size_t size, const std::nothrow_t&) noexcept {                           \
    return fast_alloc(size,                                                    \
                      CppPolicy().WithSecurityToken<TokenId{id}>().Nothrow()); \
  }                                                                            \
  void* __alloc_token_##id##__ZnamRKSt9nothrow_t(size_t,                       \
                                                 const std::nothrow_t&)        \
      TCMALLOC_ALIAS(__alloc_token_##id##__ZnwmRKSt9nothrow_t);                \
  void* __alloc_token_##id##__ZnwmSt11align_val_t(                             \
      size_t size, std::align_val_t alignment) {                               \
    return fast_alloc(                                                         \
        size,                                                                  \
        CppPolicy().WithSecurityToken<TokenId{id}>().AlignAs(alignment));      \
  }                                                                            \
  void* __alloc_token_##id##__ZnamSt11align_val_t(size_t, std::align_val_t)    \
      TCMALLOC_ALIAS(__alloc_token_##id##__ZnwmSt11align_val_t);               \
  void* __alloc_token_##id##__ZnwmSt11align_val_tRKSt9nothrow_t(               \
      size_t size, std::align_val_t alignment,                                 \
      const std::nothrow_t&) noexcept {                                        \
    return fast_alloc(                                                         \
        size, CppPolicy().WithSecurityToken<TokenId{id}>().Nothrow().AlignAs(  \
                  alignment));                                                 \
  }                                                                            \
  void* __alloc_token_##id##__ZnamSt11align_val_tRKSt9nothrow_t(               \
      size_t, std::align_val_t,                                                \
      const std::                                                              \
          nothrow_t&) noexcept TCMALLOC_ALIAS(__alloc_token_##id##__ZnwmSt11align_val_tRKSt9nothrow_t);

#ifndef TCMALLOC_INTERNAL_METHODS_ONLY
#define DEFINE_ALLOC_TOKEN_NEW_EXTENSION(id)                                                                        \
  void* __alloc_token_##id##__Znwm12__hot_cold_t(size_t size,                                                       \
                                                 __hot_cold_t hot_cold) {                                           \
    return fast_alloc(                                                                                              \
        size,                                                                                                       \
        CppPolicy().WithSecurityToken<TokenId{id}>().AccessAs(hot_cold));                                           \
  }                                                                                                                 \
  void* __alloc_token_##id##__ZnwmRKSt9nothrow_t12__hot_cold_t(                                                     \
      size_t size, const std::nothrow_t&, __hot_cold_t hot_cold) noexcept {                                         \
    return fast_alloc(                                                                                              \
        size, CppPolicy().WithSecurityToken<TokenId{id}>().Nothrow().AccessAs(                                      \
                  hot_cold));                                                                                       \
  }                                                                                                                 \
  void* __alloc_token_##id##__ZnwmSt11align_val_t12__hot_cold_t(                                                    \
      size_t size, std::align_val_t align, __hot_cold_t hot_cold) {                                                 \
    return fast_alloc(                                                                                              \
        size,                                                                                                       \
        CppPolicy().WithSecurityToken<TokenId{id}>().AlignAs(align).AccessAs(                                       \
            hot_cold));                                                                                             \
  }                                                                                                                 \
  void* __alloc_token_##id##__ZnwmSt11align_val_tRKSt9nothrow_t12__hot_cold_t(                                      \
      size_t size, std::align_val_t align, const std::nothrow_t&,                                                   \
      __hot_cold_t hot_cold) noexcept {                                                                             \
    return fast_alloc(size, CppPolicy()                                                                             \
                                .WithSecurityToken<TokenId{id}>()                                                   \
                                .Nothrow()                                                                          \
                                .AlignAs(align)                                                                     \
                                .AccessAs(hot_cold));                                                               \
  }                                                                                                                 \
  void* __alloc_token_##id##__Znam12__hot_cold_t(size_t, __hot_cold_t)                                              \
      TCMALLOC_ALIAS(__alloc_token_##id##__Znwm12__hot_cold_t);                                                     \
  void* __alloc_token_##id##__ZnamRKSt9nothrow_t12__hot_cold_t(                                                     \
      size_t, const std::nothrow_t&,                                                                                \
      __hot_cold_t) noexcept TCMALLOC_ALIAS(__alloc_token_##id##__ZnwmRKSt9nothrow_t12__hot_cold_t);                \
  void* __alloc_token_##id##__ZnamSt11align_val_t12__hot_cold_t(                                                    \
      size_t, std::align_val_t, __hot_cold_t)                                                                       \
      TCMALLOC_ALIAS(__alloc_token_##id##__ZnwmSt11align_val_t12__hot_cold_t);                                      \
  void* __alloc_token_##id##__ZnamSt11align_val_tRKSt9nothrow_t12__hot_cold_t(                                      \
      size_t, std::align_val_t, const std::nothrow_t&,                                                              \
      __hot_cold_t) noexcept TCMALLOC_ALIAS(__alloc_token_##id##__ZnwmSt11align_val_tRKSt9nothrow_t12__hot_cold_t); \
  __sized_ptr_t __alloc_token_##id##___size_returning_new(size_t size) {                                            \
    return fast_alloc(                                                                                              \
        size, CppPolicy().WithSecurityToken<TokenId{id}>().SizeReturning());                                        \
  }                                                                                                                 \
  __sized_ptr_t __alloc_token_##id##___size_returning_new_aligned(                                                  \
      size_t size, std::align_val_t alignment) {                                                                    \
    return fast_alloc(size, CppPolicy()                                                                             \
                                .WithSecurityToken<TokenId{id}>()                                                   \
                                .AlignAs(alignment)                                                                 \
                                .SizeReturning());                                                                  \
  }                                                                                                                 \
  __sized_ptr_t __alloc_token_##id##___size_returning_new_hot_cold(                                                 \
      size_t size, __hot_cold_t hot_cold) {                                                                         \
    return fast_alloc(size, CppPolicy()                                                                             \
                                .WithSecurityToken<TokenId{id}>()                                                   \
                                .AccessAs(hot_cold)                                                                 \
                                .SizeReturning());                                                                  \
  }                                                                                                                 \
  __sized_ptr_t __alloc_token_##id##___size_returning_new_aligned_hot_cold(                                         \
      size_t size, std::align_val_t alignment, __hot_cold_t hot_cold) {                                             \
    return fast_alloc(size, CppPolicy()                                                                             \
                                .WithSecurityToken<TokenId{id}>()                                                   \
                                .AlignAs(alignment)                                                                 \
                                .AccessAs(hot_cold)                                                                 \
                                .SizeReturning());                                                                  \
  }

#define DEFINE_ALLOC_TOKEN_STDLIB(id)                                          \
  void* __alloc_token_##id##_malloc(size_t size) noexcept {                    \
    return fast_alloc(size, MallocPolicy().WithSecurityToken<TokenId{id}>());  \
  }                                                                            \
  void* __alloc_token_##id##_realloc(void* ptr, size_t size) noexcept {        \
    if (ptr == nullptr) {                                                      \
      return fast_alloc(size,                                                  \
                        MallocPolicy().WithSecurityToken<TokenId{id}>());      \
    }                                                                          \
    if (size == 0) {                                                           \
      do_free(ptr, MallocPolicy().WithSecurityToken<TokenId{id}>());           \
      return nullptr;                                                          \
    }                                                                          \
    return do_realloc(ptr, size, TokenId{id});                                 \
  }                                                                            \
  void* __alloc_token_##id##_reallocarray(void* ptr, size_t n,                 \
                                          size_t elem_size) noexcept {         \
    size_t size;                                                               \
    if (ABSL_PREDICT_FALSE(MultiplyOverflow(n, elem_size, &size))) {           \
      return MallocPolicy::handle_oom(std::numeric_limits<size_t>::max());     \
    }                                                                          \
    if (ptr == nullptr) {                                                      \
      return fast_alloc(size,                                                  \
                        MallocPolicy().WithSecurityToken<TokenId{id}>());      \
    }                                                                          \
    if (size == 0) {                                                           \
      do_free(ptr, MallocPolicy().WithSecurityToken<TokenId{id}>());           \
      return nullptr;                                                          \
    }                                                                          \
    return do_realloc(ptr, size, TokenId{id});                                 \
  }                                                                            \
  void* __alloc_token_##id##_calloc(size_t n, size_t elem_size) noexcept {     \
    size_t size;                                                               \
    if (ABSL_PREDICT_FALSE(MultiplyOverflow(n, elem_size, &size))) {           \
      return MallocPolicy::handle_oom(std::numeric_limits<size_t>::max());     \
    }                                                                          \
    void* result =                                                             \
        fast_alloc(size, MallocPolicy().WithSecurityToken<TokenId{id}>());     \
    if (ABSL_PREDICT_TRUE(result != nullptr)) {                                \
      memset(result, 0, size);                                                 \
    }                                                                          \
    return result;                                                             \
  }                                                                            \
  void* __alloc_token_##id##_memalign(size_t align, size_t size) noexcept {    \
    return fast_alloc(                                                         \
        size, MallocPolicy().WithSecurityToken<TokenId{id}>().AlignAs(align)); \
  }                                                                            \
  void* __alloc_token_##id##_aligned_alloc(size_t align,                       \
                                           size_t size) noexcept {             \
    if (ABSL_PREDICT_FALSE(!absl::has_single_bit(align))) {                    \
      errno = EINVAL;                                                          \
      return nullptr;                                                          \
    }                                                                          \
    return fast_alloc(                                                         \
        size, MallocPolicy().WithSecurityToken<TokenId{id}>().AlignAs(align)); \
  }                                                                            \
  void* __alloc_token_##id##_valloc(size_t size) noexcept {                    \
    return fast_alloc(size,                                                    \
                      MallocPolicy().WithSecurityToken<TokenId{id}>().AlignAs( \
                          GetPageSize()));                                     \
  }                                                                            \
  void* __alloc_token_##id##_pvalloc(size_t size) noexcept {                   \
    size_t page_size = GetPageSize();                                          \
    if (size == 0) {                                                           \
      size = page_size;                                                        \
    }                                                                          \
    size = (size + page_size - 1) & ~(page_size - 1);                          \
    return fast_alloc(                                                         \
        size,                                                                  \
        MallocPolicy().WithSecurityToken<TokenId{id}>().AlignAs(page_size));   \
  }                                                                            \
  int __alloc_token_##id##_posix_memalign(void** result_ptr, size_t align,     \
                                          size_t size) noexcept {              \
    TC_ASSERT_NE(result_ptr, nullptr);                                         \
    if (ABSL_PREDICT_FALSE(((align % sizeof(void*)) != 0) ||                   \
                           !absl::has_single_bit(align))) {                    \
      return EINVAL;                                                           \
    }                                                                          \
    void* result = fast_alloc(                                                 \
        size, MallocPolicy().WithSecurityToken<TokenId{id}>().AlignAs(align)); \
    if (ABSL_PREDICT_FALSE(result == nullptr)) {                               \
      return ENOMEM;                                                           \
    }                                                                          \
    *result_ptr = result;                                                      \
    return 0;                                                                  \
  }

#define DEFINE_ALLOC_TOKEN_VARIANTS(id) \
  DEFINE_ALLOC_TOKEN_NEW(id)            \
  DEFINE_ALLOC_TOKEN_NEW_EXTENSION(id)  \
  DEFINE_ALLOC_TOKEN_STDLIB(id)

#ifdef __SANITIZE_ALLOC_TOKEN__
#ifndef ALLOC_TOKEN_MAX
#error "Define ALLOC_TOKEN_MAX to match -falloc-token-max=<max number of IDs>"
#endif
static_assert(ALLOC_TOKEN_MAX == 2);
#endif  // __SANITIZE_ALLOC_TOKEN__

extern "C" {
DEFINE_ALLOC_TOKEN_VARIANTS(0)
DEFINE_ALLOC_TOKEN_VARIANTS(1)
#ifdef ALLOC_TOKEN_FALLBACK
// Define the functions for the fallback token ID if overridden with -mllvm
// -alloc-token-fallback=N; should fall outside the range of normal token IDs.
static_assert(ALLOC_TOKEN_FALLBACK >= ALLOC_TOKEN_MAX);
DEFINE_ALLOC_TOKEN_VARIANTS(ALLOC_TOKEN_FALLBACK)
#endif
}  // extern "C"
#endif  // TCMALLOC_INTERNAL_METHODS_ONLY

GOOGLE_MALLOC_SECTION_END
