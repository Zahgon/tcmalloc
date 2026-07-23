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

#include <setjmp.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <random>
#include <type_traits>
#include <variant>
#include <vector>

#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "absl/types/span.h"
#include "tcmalloc/common.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/sampled_allocation.h"
#include "tcmalloc/pages.h"
#include "tcmalloc/sizemap.h"
#include "tcmalloc/span.h"
#include "tcmalloc/testing/testutil.h"

namespace tcmalloc::tcmalloc_internal {
namespace {

auto AnyLength() { __builtin_trap() /* STUB: not implemented */; }

auto AnyPositiveLength() { __builtin_trap() /* STUB: not implemented */; }

auto AnyPageId() { __builtin_trap() /* STUB: not implemented */; }

struct Alloc {
  uint8_t count;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Alloc& a) { __builtin_trap() /* STUB: not implemented */; }
};

struct Shuffle {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Shuffle& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct Dealloc {
  uint8_t count;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Dealloc& d) { __builtin_trap() /* STUB: not implemented */; }
};

struct DeallocNoRemove {
  uint8_t count;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const DeallocNoRemove& d) { __builtin_trap() /* STUB: not implemented */; }
};

// Pushes objects into the Span using the ObjIdx interface.
struct DeallocIndex {
  uint8_t count;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const DeallocIndex& d) { __builtin_trap() /* STUB: not implemented */; }
};

// TODO(b/457842787): Include DeallocNoRemove in variant list.
using Instruction = std::variant<Alloc, Shuffle, Dealloc, DeallocIndex>;

void FuzzSpanInstructions(size_t object_size_direct, Length num_pages_direct,
                          uint8_t num_objects_to_move,
                          std::vector<Instruction> instructions) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(SpanTest, FuzzSpanInstructions)
    .WithDomains(fuzztest::Arbitrary<size_t>(), AnyLength(),
                 fuzztest::Arbitrary<uint8_t>(),
                 fuzztest::Arbitrary<std::vector<Instruction>>());

void FuzzSpan(size_t object_size, Length num_pages, size_t num_to_move,
              size_t initial_objects_at_build, uint64_t alloc_time) { __builtin_trap() /* STUB: not implemented */; }

TEST(SpanTest, Regression1) { FuzzSpan(2560, Length(40), 6, 16, 0); }

TEST(SpanTest, Fuzz6321706670620672) { FuzzSpan(262144, Length(32), 32, 1, 0); }

TEST(SpanTest, Crash01d72a40d5815461b92d3f7c0f6377fd441b0034) {
  FuzzSpan(2560, Length(0), 9, 16, 0);
}

TEST(SpanTest, Crash32697afd59029eb8356fee8ba568e7f6b58d728f) {
  FuzzSpan(2560, Length(24), 6, 16, 0);
}

TEST(SpanTest, Crash42b80edf9551d1095aebb6724c070ee43d490125) {
  FuzzSpan(2560, Length(18), 0, 16, 0);
}

TEST(SpanTest, Crash500955af6568b0ed234bd40d6a01af496ba15eb2) {
  FuzzSpan(2560, Length(18), 6, 16, 0);
}

TEST(SpanTest, Crash6ef2b6ae2246d1bda0190983b1007df2699e7738) {
  FuzzSpan(41984, Length(2), 39, 60, 0);
}

TEST(SpanTest, Crash746940d0368bfe3e4a94b60659eeb6cb87106618) {
  FuzzSpan(0, Length(1), 0, 1, 0);
}

TEST(SpanTest, Testcase5877384059617280) {
  FuzzSpan(8, Length(1), 8, 1024, 13683181415406439436ull);
}

FUZZ_TEST(SpanTest, FuzzSpan)
    .WithDomains(fuzztest::InRange<size_t>(0, kMaxSize), AnyLength(),
                 fuzztest::Arbitrary<size_t>(), fuzztest::Arbitrary<size_t>(),
                 fuzztest::Arbitrary<uint64_t>());

void FuzzSpanSampling(PageId start, Length num_pages) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(SpanTest, FuzzSpanSampling)
    .WithDomains(AnyPageId(), AnyPositiveLength());

TEST(SpanTest, FuzzSpanSamplingRegression) {
  FuzzSpanSampling(PageId(34359738367), Length(1));
  FuzzSpanSampling(PageId(1), Length(18446744073709551614ull));
}

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal
