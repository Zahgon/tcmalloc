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
#include <malloc.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <variant>
#include <vector>

#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "absl/types/span.h"
#include "tcmalloc/common.h"
#include "tcmalloc/internal/affinity.h"
#include "tcmalloc/internal/memory_tag.h"
#include "tcmalloc/malloc_extension.h"
#include "tcmalloc/parameters.h"
#include "tcmalloc/static_vars.h"
#include "tcmalloc/testing/testutil.h"

#if defined(__SANITIZE_ALLOC_TOKEN__)
#define ATTRIBUTE_NO_SANITIZE_ALLOC_TOKEN \
  __attribute__((no_sanitize("alloc-token")))
#else
#define ATTRIBUTE_NO_SANITIZE_ALLOC_TOKEN
#endif

#define DECLARE_ALLOC_TOKEN_NEW(id)                                          \
  void* __alloc_token_##id##__Znwm(size_t);                                  \
  void* __alloc_token_##id##__Znam(size_t);                                  \
  void* __alloc_token_##id##__ZnwmRKSt9nothrow_t(                            \
      size_t size, const std::nothrow_t&) noexcept;                          \
  void* __alloc_token_##id##__ZnamRKSt9nothrow_t(size_t,                     \
                                                 const std::nothrow_t&);     \
  void* __alloc_token_##id##__ZnwmSt11align_val_t(size_t, std::align_val_t); \
  void* __alloc_token_##id##__ZnamSt11align_val_t(size_t, std::align_val_t); \
  void* __alloc_token_##id##__ZnwmSt11align_val_tRKSt9nothrow_t(             \
      size_t, std::align_val_t, const std::nothrow_t&) noexcept;             \
  void* __alloc_token_##id##__ZnamSt11align_val_tRKSt9nothrow_t(             \
      size_t, std::align_val_t, const std::nothrow_t&) noexcept;

#define DECLARE_ALLOC_TOKEN_NEW_EXTENSION(id)                                  \
  void* __alloc_token_##id##__Znwm12__hot_cold_t(size_t, __hot_cold_t);        \
  void* __alloc_token_##id##__ZnwmRKSt9nothrow_t12__hot_cold_t(                \
      size_t, const std::nothrow_t&, __hot_cold_t) noexcept;                   \
  void* __alloc_token_##id##__ZnwmSt11align_val_t12__hot_cold_t(               \
      size_t, std::align_val_t, __hot_cold_t);                                 \
  void* __alloc_token_##id##__ZnwmSt11align_val_tRKSt9nothrow_t12__hot_cold_t( \
      size_t, std::align_val_t, const std::nothrow_t&, __hot_cold_t) noexcept; \
  void* __alloc_token_##id##__Znam12__hot_cold_t(size_t, __hot_cold_t);        \
  void* __alloc_token_##id##__ZnamRKSt9nothrow_t12__hot_cold_t(                \
      size_t, const std::nothrow_t&, __hot_cold_t) noexcept;                   \
  void* __alloc_token_##id##__ZnamSt11align_val_t12__hot_cold_t(               \
      size_t, std::align_val_t, __hot_cold_t);                                 \
  void* __alloc_token_##id##__ZnamSt11align_val_tRKSt9nothrow_t12__hot_cold_t( \
      size_t, std::align_val_t, const std::nothrow_t&, __hot_cold_t) noexcept; \
  __sized_ptr_t __alloc_token_##id##___size_returning_new(size_t);             \
  __sized_ptr_t __alloc_token_##id##___size_returning_new_aligned(             \
      size_t, std::align_val_t);                                               \
  __sized_ptr_t __alloc_token_##id##___size_returning_new_hot_cold(            \
      size_t, __hot_cold_t);                                                   \
  __sized_ptr_t __alloc_token_##id##___size_returning_new_aligned_hot_cold(    \
      size_t, std::align_val_t, __hot_cold_t);

#define DECLARE_ALLOC_TOKEN_STDLIB(id)                                     \
  void* __alloc_token_##id##_malloc(size_t) noexcept;                      \
  void* __alloc_token_##id##_realloc(void*, size_t) noexcept;              \
  void* __alloc_token_##id##_reallocarray(void*, size_t, size_t) noexcept; \
  void* __alloc_token_##id##_calloc(size_t, size_t) noexcept;              \
  void* __alloc_token_##id##_memalign(size_t, size_t) noexcept;            \
  void* __alloc_token_##id##_aligned_alloc(size_t, size_t) noexcept;       \
  void* __alloc_token_##id##_valloc(size_t) noexcept;                      \
  void* __alloc_token_##id##_pvalloc(size_t) noexcept;                     \
  int __alloc_token_##id##_posix_memalign(void**, size_t, size_t) noexcept;

namespace {

extern "C" {
DECLARE_ALLOC_TOKEN_NEW(0)
DECLARE_ALLOC_TOKEN_STDLIB(0)
DECLARE_ALLOC_TOKEN_NEW_EXTENSION(0)
DECLARE_ALLOC_TOKEN_NEW(1)
DECLARE_ALLOC_TOKEN_STDLIB(1)
DECLARE_ALLOC_TOKEN_NEW_EXTENSION(1)
}  // extern "C"

using fuzztest::Arbitrary;
using fuzztest::ElementOf;
using fuzztest::FlatMap;
using fuzztest::InRange;
using fuzztest::Just;
using fuzztest::Map;
using fuzztest::OneOf;
using fuzztest::StructOf;
using fuzztest::VariantOf;
using fuzztest::VectorOf;

using tcmalloc::tcmalloc_internal::HeapPartitioningMode;
using tcmalloc::tcmalloc_internal::Parameters;

enum class AllocTokenId { NO_ALLOC_TOKEN, ID0, ID1 };
enum class AllocType {
  MALLOC,
  NEW,
  NEW_ARRAY,
  CALLOC,
  MEMALIGN,
  NEW_NOTHROW,
  NEW_ARRAY_NOTHROW,
  NEW_ALIGNED,
  NEW_ARRAY_ALIGNED,
  NEW_ALIGNED_NOTHROW,
  NEW_ARRAY_ALIGNED_NOTHROW,
  NEW_HOT_COLD,
  NEW_NOTHROW_HOT_COLD,
  NEW_ALIGNED_HOT_COLD,
  NEW_ALIGNED_NOTHROW_HOT_COLD,
  NEW_ARRAY_HOT_COLD,
  NEW_ARRAY_NOTHROW_HOT_COLD,
  NEW_ARRAY_ALIGNED_HOT_COLD,
  NEW_ARRAY_ALIGNED_NOTHROW_HOT_COLD,
  SIZE_RETURNING_NEW,
  SIZE_RETURNING_NEW_ALIGNED,
  SIZE_RETURNING_NEW_HOT_COLD,
  SIZE_RETURNING_NEW_ALIGNED_HOT_COLD,
};

// Represents an allocation action
struct AllocationOp {
  AllocTokenId token_id;
  AllocType type;
  size_t size;
  size_t alignment = 0;  // for MEMALIGN and NEW_ALIGNED*
  __hot_cold_t hot_cold = static_cast<__hot_cold_t>(255);
};

// Represents a deallocation action, targeting an index in our live_allocs
// vector
struct DeallocationOp {
  size_t index;
  bool is_sized;
};

using Action = std::variant<AllocationOp, DeallocationOp>;

// Keeps track of a single live allocation
struct AllocationRecord {
  void* ptr;
  AllocType type;
  size_t size;           // For sized delete
  size_t alignment = 0;  // For aligned delete
};

// Helper to call the correct allocation function
ATTRIBUTE_NO_SANITIZE_ALLOC_TOKEN void* PerformAllocate(
    const AllocationOp& op) { __builtin_trap() /* STUB: not implemented */; }

// Helper to call the correct deallocation function
void PerformDeallocate(const AllocationRecord& record, bool is_sized) { __builtin_trap() /* STUB: not implemented */; }

static inline bool IsColdOrSampled(tcmalloc::tcmalloc_internal::MemoryTag tag) { __builtin_trap() /* STUB: not implemented */; }

static inline bool IsPartitionZero(tcmalloc::tcmalloc_internal::MemoryTag tag) { __builtin_trap() /* STUB: not implemented */; }

static inline bool IsPartitionOne(tcmalloc::tcmalloc_internal::MemoryTag tag) { __builtin_trap() /* STUB: not implemented */; }

void RandomizedAllocateAndDeallocateFuzzTest(
    const std::vector<Action>& actions) { __builtin_trap() /* STUB: not implemented */; }

// FuzzTest Domain Definitions

auto AllocTokenIdDomain() { __builtin_trap() /* STUB: not implemented */; }

auto AllocTypeDomain() { __builtin_trap() /* STUB: not implemented */; }

auto SizeDomain() { __builtin_trap() /* STUB: not implemented */; }

auto AlignmentDomain() { __builtin_trap() /* STUB: not implemented */; }
auto HotColdDomain() { __builtin_trap() /* STUB: not implemented */; }

auto AllocationOpDomain() { __builtin_trap() /* STUB: not implemented */; }

auto DeallocationOpDomain() { __builtin_trap() /* STUB: not implemented */; }

auto ActionDomain() { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(SecurityHeapPartitioning, RandomizedAllocateAndDeallocateFuzzTest)
    .WithDomains(VectorOf(ActionDomain()).WithMinSize(1).WithMaxSize(512));

}  // namespace
