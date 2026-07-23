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

#include <cstddef>
#include <vector>

#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "absl/types/span.h"
#include "tcmalloc/common.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/size_class_info.h"
#include "tcmalloc/sizemap.h"
#include "tcmalloc/tcmalloc_policy.h"

namespace tcmalloc::tcmalloc_internal {
namespace {

struct FuzzSizeClassInfo {
  uint32_t size;
  uint32_t pages;
  uint8_t num_to_move;
};

void FuzzSizeMap(const std::vector<FuzzSizeClassInfo>& fuzz_info) { __builtin_trap() /* STUB: not implemented */; }

void FuzzGetSizeClass(size_t size) { __builtin_trap() /* STUB: not implemented */; }

void FuzzGetSizeClassWithAlignment(size_t size, size_t alignment) { __builtin_trap() /* STUB: not implemented */; }

void FuzzSizeClass(size_t size) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(SizeMapTest, FuzzSizeMap);
FUZZ_TEST(SizeMapTest, FuzzGetSizeClass);
FUZZ_TEST(SizeMapTest, FuzzGetSizeClassWithAlignment)
    .WithDomains(fuzztest::Arbitrary<size_t>(),
                 fuzztest::Map([](size_t k) { return size_t{1} << k; },
                               fuzztest::InRange<size_t>(0, kHugePageShift)));
FUZZ_TEST(SizeMapTest, FuzzSizeClass);

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal
