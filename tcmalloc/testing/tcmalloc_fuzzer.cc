// Copyright 2025 The TCMalloc Authors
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

#include <cstddef>
#include <new>

#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "fuzztest/init_fuzztest.h"
#include "absl/numeric/bits.h"
#include "tcmalloc/common.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/tcmalloc.h"

namespace tcmalloc::tcmalloc_internal {
namespace {

inline constexpr size_t kFuzzingMaxSize = kMaxSize * 2 + 1;

size_t GetPageSizeLog2() { __builtin_trap() /* STUB: not implemented */; }

size_t PickDeleteSize(size_t min, size_t max, double scale) { __builtin_trap() /* STUB: not implemented */; }

void MallocFreeSized(size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, MallocFreeSized)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void MallocReallocFreeSized(size_t a, size_t b) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, MallocReallocFreeSized)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize),
                 fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void AlignedAllocFreeAlignedSized(size_t alignment_log2, size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, AlignedAllocFreeAlignedSized)
    .WithDomains(fuzztest::InRange(size_t{0}, GetPageSizeLog2()),
                 fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void AllocAtLeastFreeAllocatedSize(size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, AllocAtLeastFreeAllocatedSize)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void AllocAtLeastFreeRequestedSize(size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, AllocAtLeastFreeRequestedSize)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void AllocAtLeastFreeSized(size_t size, double delete_size_scale) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, AllocAtLeastFreeSized)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize),
                 fuzztest::InRange(0.0, 1.0));

void AlignedAllocAtLeastFreeAllocatedSizeAligned(size_t alignment_log2,
                                                 size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, AlignedAllocAtLeastFreeAllocatedSizeAligned)
    .WithDomains(fuzztest::InRange(size_t{0}, GetPageSizeLog2()),
                 fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void AlignedAllocAtLeastFreeRequestedSizeAligned(size_t alignment_log2,
                                                 size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, AlignedAllocAtLeastFreeRequestedSizeAligned)
    .WithDomains(fuzztest::InRange(size_t{0}, GetPageSizeLog2()),
                 fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void AlignedAllocAtLeastFreeSizedAligned(size_t alignment_log2, size_t size,
                                         double delete_size_scale) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, AlignedAllocAtLeastFreeSizedAligned)
    .WithDomains(fuzztest::InRange(size_t{0}, GetPageSizeLog2()),
                 fuzztest::InRange(size_t{0}, kFuzzingMaxSize),
                 fuzztest::InRange(0.0, 1.0));

void NewSizedDelete(size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, NewSizedDelete)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void AlignedNewDelete(size_t size, std::align_val_t align) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, AlignedNewDelete)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize),
                 fuzztest::Map(
                     [](size_t v) {
                       return static_cast<std::align_val_t>(1ULL << v);
                     },
                     fuzztest::InRange<size_t>(0, GetPageSizeLog2())));

void AlignedNewSizedDelete(size_t size, std::align_val_t align) { __builtin_trap() /* STUB: not implemented */; }

TEST(TCMallocFuzzTest, AlignedNewSizedDeleteRegression) {
  AlignedNewSizedDelete(0, std::align_val_t{1});
  AlignedNewSizedDelete(0, std::align_val_t{2097152});
}

FUZZ_TEST(TCMalloc, AlignedNewSizedDelete)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize),
                 fuzztest::Map(
                     [](size_t v) {
                       return static_cast<std::align_val_t>(1ULL << v);
                     },
                     fuzztest::InRange<size_t>(0, GetPageSizeLog2())));

void SizeReturningNewDeleteAllocatedSize(size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, SizeReturningNewDeleteAllocatedSize)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void SizeReturningNewDeleteRequestedSize(size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, SizeReturningNewDeleteRequestedSize)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void SizeReturningNewDeleteSized(size_t size, double delete_size_scale) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, SizeReturningNewDeleteSized)
    .WithDomains(fuzztest::InRange(size_t{0}, kFuzzingMaxSize),
                 fuzztest::InRange(0.0, 1.0));

void SizeReturningNewAlignedDeleteAllocatedSizeAligned(size_t alignment_log2,
                                                       size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, SizeReturningNewAlignedDeleteAllocatedSizeAligned)
    .WithDomains(fuzztest::InRange(size_t{0}, GetPageSizeLog2()),
                 fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void SizeReturningNewAlignedDeleteRequestedSizeAligned(size_t alignment_log2,
                                                       size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, SizeReturningNewAlignedDeleteRequestedSizeAligned)
    .WithDomains(fuzztest::InRange(size_t{0}, GetPageSizeLog2()),
                 fuzztest::InRange(size_t{0}, kFuzzingMaxSize));

void SizeReturningNewAlignedDeleteSizedAligned(size_t alignment_log2,
                                               size_t size,
                                               double delete_size_scale) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(TCMalloc, SizeReturningNewAlignedDeleteSizedAligned)
    .WithDomains(fuzztest::InRange(size_t{0}, GetPageSizeLog2()),
                 fuzztest::InRange(size_t{0}, kFuzzingMaxSize),
                 fuzztest::InRange(0.0, 1.0));

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal

int main(int argc, char** argv) { __builtin_trap() /* STUB: not implemented */; }
