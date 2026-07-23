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

#include <setjmp.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <optional>

#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "fuzztest/init_fuzztest.h"
#include "absl/base/casts.h"
#include "absl/log/check.h"
#include "absl/log/log.h"
#include "absl/numeric/bits.h"
#include "tcmalloc/common.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/memory_tag.h"
#include "tcmalloc/internal_malloc_extension.h"
#include "tcmalloc/malloc_extension.h"
#include "tcmalloc/tcmalloc.h"
#include "tcmalloc/testing/testutil.h"

namespace tcmalloc::tcmalloc_internal {
namespace {

void WildPointerUnsizedDelete(uintptr_t ptr) { __builtin_trap() /* STUB: not implemented */; }

TEST(MemoryErrorsFuzzTest, WildPointerUnsizedDeleteRegression) {
  WildPointerUnsizedDelete(0);
  WildPointerUnsizedDelete(1);
  WildPointerUnsizedDelete(5351867499084745203ull);
  WildPointerUnsizedDelete(5351867499084745200ull);
}

FUZZ_TEST(MemoryErrorsFuzzTest, WildPointerUnsizedDelete);

void WildPointerRealloc(uintptr_t ptr, size_t new_size) { __builtin_trap() /* STUB: not implemented */; }

TEST(MemoryErrorsFuzzTest, WildPointerReallocRegression) {
  WildPointerRealloc(4406726867650173363ull, 1);
}

// TODO: b/457842787 - Re-enable once the test is fixed.
FUZZ_TEST(DISABLED_MemoryErrorsFuzzTest, WildPointerRealloc);

void WildPointerSizedDelete(uintptr_t ptr, size_t size) { __builtin_trap() /* STUB: not implemented */; }

TEST(MemoryErrorsFuzzTest, WildPointerSizedDeleteRegression) {
  WildPointerSizedDelete(18446744073709551615ull, 18446744073709551615ull);
  WildPointerSizedDelete(0, 18446744073709551615ull);
}

// TODO: b/457842787 - Re-enable once the test is fixed.
TEST(MemoryErrorsFuzzTest, DISABLED_WildPointerSizedDeleteRegression2) {
  WildPointerSizedDelete(17592186048512ull, 0);
}

// TODO: b/457842787 - Re-enable once the test is fixed.
FUZZ_TEST(DISABLED_MemoryErrorsFuzzTest, WildPointerSizedDelete);

void MismatchedSizedDelete(size_t allocated, size_t deallocated) { __builtin_trap() /* STUB: not implemented */; }

TEST(MemoryErrorsFuzzTest, MismatchedSizedDeleteRegression) {
  MismatchedSizedDelete(7947537452012049129, 0);
}

// TODO: b/457842787 - Re-enable once the test is fixed.
TEST(MemoryErrorsFuzzTest, DISABLED_MismatchedSizedDeleteRegression2) {
  MismatchedSizedDelete(549755813888, 15561727408584254371ull);
}

// TODO: b/457842787 - Re-enable once the test is fixed.
FUZZ_TEST(DISABLED_MemoryErrorsFuzzTest, MismatchedSizedDelete);

void MismatchedAlignedDelete(
    size_t size, std::optional<std::align_val_t> allocated_alignment,
    std::optional<std::align_val_t> deallocated_alignment) { __builtin_trap() /* STUB: not implemented */; }

// TODO: b/457842787 - Re-enable once the test is fixed.
FUZZ_TEST(DISABLED_MemoryErrorsFuzzTest, MismatchedAlignedDelete)
    .WithDomains(
        fuzztest::Arbitrary<size_t>(),
        fuzztest::OptionalOf(fuzztest::Map(
            [](size_t v) { return static_cast<std::align_val_t>(1ULL << v); },
            fuzztest::InRange<size_t>(0, kHugePageShift))),
        fuzztest::OptionalOf(fuzztest::Map(
            [](size_t v) { return static_cast<std::align_val_t>(1ULL << v); },
            fuzztest::InRange<size_t>(0, kHugePageShift))));

void MismatchedAlignedFree(size_t size,
                           std::optional<size_t> allocated_alignment,
                           std::optional<size_t> deallocated_alignment) { __builtin_trap() /* STUB: not implemented */; }

// TODO: b/457842787 - Re-enable once the test is fixed.
FUZZ_TEST(DISABLED_MemoryErrorsFuzzTest, MismatchedAlignedFree)
    .WithDomains(fuzztest::Arbitrary<size_t>(),
                 fuzztest::OptionalOf(fuzztest::Map(
                     [](size_t v) { return static_cast<size_t>(1ULL << v); },
                     fuzztest::InRange<size_t>(0, kHugePageShift))),
                 fuzztest::OptionalOf(fuzztest::Map(
                     [](size_t v) { return static_cast<size_t>(1ULL << v); },
                     fuzztest::InRange<size_t>(0, kHugePageShift))));

void MisalignedPointer(size_t size, std::optional<hot_cold_t> hot_cold,
                       std::optional<std::align_val_t> alignment,
                       std::align_val_t misalignment, bool sized) { __builtin_trap() /* STUB: not implemented */; }

// TODO: b/457842787 - Re-enable once the test is fixed.
FUZZ_TEST(DISABLED_MemoryErrorsFuzzTest, MisalignedPointer)
    .WithDomains(
        fuzztest::Arbitrary<size_t>(),
        fuzztest::OptionalOf(
            fuzztest::Map([](uint8_t v) { return static_cast<hot_cold_t>(v); },
                          fuzztest::Arbitrary<uint8_t>())),
        fuzztest::OptionalOf(fuzztest::Map(
            [](size_t v) { return static_cast<std::align_val_t>(1ULL << v); },
            fuzztest::InRange<size_t>(0, kHugePageShift))),
        fuzztest::Map([](size_t v) { return static_cast<std::align_val_t>(v); },
                      fuzztest::Arbitrary<size_t>()),
        fuzztest::Arbitrary<bool>());

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal

int main(int argc, char** argv) { __builtin_trap() /* STUB: not implemented */; }
