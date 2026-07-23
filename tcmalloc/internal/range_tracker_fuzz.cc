// Copyright 2026 The TCMalloc Authors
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

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "absl/types/span.h"
#include "tcmalloc/internal/range_tracker.h"

namespace tcmalloc::tcmalloc_internal {
namespace {

void FuzzBitmapPopBatch(const std::array<bool, 128>& bits_to_set,
                        size_t limit) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(BitmapFuzzTest, FuzzBitmapPopBatch)
    .WithDomains(fuzztest::Arbitrary<std::array<bool, 128>>(),
                 fuzztest::InRange<size_t>(0, 128));

void FuzzBitmapCountBits(const std::array<bool, 253>& bits_to_set, size_t start,
                         size_t length) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(BitmapFuzzTest, FuzzBitmapCountBits)
    .WithDomains(fuzztest::Arbitrary<std::array<bool, 253>>(),
                 fuzztest::InRange<size_t>(0, 253),
                 fuzztest::InRange<size_t>(0, 253));

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal
