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

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "absl/base/attributes.h"
#include "absl/container/flat_hash_set.h"
#include "absl/log/check.h"
#include "tcmalloc/huge_cache.h"
#include "tcmalloc/huge_pages.h"
#include "tcmalloc/huge_region.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/system_allocator.h"
#include "tcmalloc/pages.h"
#include "tcmalloc/stats.h"

namespace tcmalloc::tcmalloc_internal {
namespace {

void* MakeTaggedAddress(MemoryTag tag) { __builtin_trap() /* STUB: not implemented */; }

class NilMemoryTagFunction final : public MemoryTagFunction {
 public:
  void operator()(Range r, std::optional<absl::string_view> name) override { __builtin_trap() /* STUB: not implemented */; }
};

class MockUnback final : public MemoryModifyFunction {
 public:
  [[nodiscard]] MemoryModifyStatus operator()(Range r) override { __builtin_trap() /* STUB: not implemented */; }

  absl::flat_hash_set<PageId> released_;
  bool unback_success_ = true;
  std::function<void()> release_callback_;
};

struct Allocate {
  uint32_t length;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Allocate& a) { __builtin_trap() /* STUB: not implemented */; }
};

struct Deallocate {
  uint32_t index;
  bool release;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Deallocate& d) { __builtin_trap() /* STUB: not implemented */; }
};

struct Release {
  uint32_t length;
  bool adaptive_release;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Release& r) { __builtin_trap() /* STUB: not implemented */; }
};

struct Stats {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Stats&) { __builtin_trap() /* STUB: not implemented */; }
};

struct Toggle {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Toggle&) { __builtin_trap() /* STUB: not implemented */; }
};

struct Reentrant;

struct GatherStatsPbtxt {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const GatherStatsPbtxt&) { __builtin_trap() /* STUB: not implemented */; }
};

struct PrintStats {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const PrintStats&) { __builtin_trap() /* STUB: not implemented */; }
};

using Instruction = std::variant<Allocate, Deallocate, Release, Stats, Toggle,
                                 Reentrant, GatherStatsPbtxt, PrintStats>;

struct Reentrant {
  std::vector<Instruction> subprogram;
};

template <typename Sink>
void AbslStringify(Sink& sink, const Reentrant& r) { __builtin_trap() /* STUB: not implemented */; }
void FuzzRegion(const std::vector<Instruction>& instructions,
                bool reentrant_release) { __builtin_trap() /* STUB: not implemented */; }

fuzztest::Domain<Instruction> GetInstructionDomain(int depth);

auto GetFlatInstructionDomain() { __builtin_trap() /* STUB: not implemented */; }

fuzztest::Domain<Instruction> GetInstructionDomain(int depth) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(HugeRegionTest, FuzzRegion)
    .WithDomains(fuzztest::VectorOf(GetInstructionDomain(5)),
                 fuzztest::Arbitrary<bool>());

TEST(HugeRegionTest, b339521569) {
  std::vector<Instruction> p = {
      Allocate{0},
  };

  FuzzRegion(p, false);
}

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal
