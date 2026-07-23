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
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "absl/base/attributes.h"
#include "absl/log/check.h"
#include "absl/strings/str_cat.h"
#include "absl/strings/str_format.h"
#include "absl/strings/str_join.h"
#include "absl/time/time.h"
#include "tcmalloc/common.h"
#include "tcmalloc/huge_page_aware_allocator.h"
#include "tcmalloc/huge_page_filler.h"
#include "tcmalloc/huge_pages.h"
#include "tcmalloc/huge_region.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/memory_tag.h"
#include "tcmalloc/internal/pageflags.h"
#include "tcmalloc/internal/system_allocator.h"
#include "tcmalloc/mock_huge_page_static_forwarder.h"
#include "tcmalloc/page_allocator_interface.h"
#include "tcmalloc/pages.h"
#include "tcmalloc/sizemap.h"
#include "tcmalloc/span.h"
#include "tcmalloc/stats.h"

namespace tcmalloc::tcmalloc_internal {

namespace {
using huge_page_allocator_internal::FakeStaticForwarder;
using huge_page_allocator_internal::HugePageAwareAllocator;
using huge_page_allocator_internal::HugePageAwareAllocatorOptions;

struct FuzzHugePageAwareAllocatorOptions {
  MemoryTag tag;
  HugeRegionUsageOption use_huge_region_more_often;

  explicit operator HugePageAwareAllocatorOptions() const { __builtin_trap() /* STUB: not implemented */; }

  template <typename Sink>
  friend void AbslStringify(Sink& sink,
                            const FuzzHugePageAwareAllocatorOptions& options) { __builtin_trap() /* STUB: not implemented */; }
};

class FakeStaticForwarderWithUnback : public FakeStaticForwarder {
 public:
  MemoryModifyStatus ReleasePages(Range r) { __builtin_trap() /* STUB: not implemented */; }

  void Back(Range r) { __builtin_trap() /* STUB: not implemented */; }

  Length pending_release_;
  std::function<void()> release_callback_;
};

struct Alloc {
  size_t length;
  size_t num_objects;
  size_t alignment;
  bool use_aligned;
  bool dense;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Alloc& a) { __builtin_trap() /* STUB: not implemented */; }
};

struct Dealloc {
  size_t index;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Dealloc& d) { __builtin_trap() /* STUB: not implemented */; }
};

struct ReleasePages {
  size_t desired;
  bool release_memory_to_system;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const ReleasePages& r) { __builtin_trap() /* STUB: not implemented */; }
};

struct ReleasePagesBreakingHugepages {
  size_t desired;
  bool soft_limit_exceeded;

  template <typename Sink>
  friend void AbslStringify(Sink& sink,
                            const ReleasePagesBreakingHugepages& r) { __builtin_trap() /* STUB: not implemented */; }
};

struct GatherStatsPbtxt {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const GatherStatsPbtxt& g) { __builtin_trap() /* STUB: not implemented */; }
};

struct PrintStats {
  bool everything;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const PrintStats& p) { __builtin_trap() /* STUB: not implemented */; }
};

struct GatherAndCheckStats {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const GatherAndCheckStats& g) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetFillerSkipSubreleaseShortInterval {
  int64_t duration_ns;

  template <typename Sink>
  friend void AbslStringify(Sink& sink,
                            const SetFillerSkipSubreleaseShortInterval& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetFillerSkipSubreleaseLongInterval {
  int64_t duration_ns;

  template <typename Sink>
  friend void AbslStringify(Sink& sink,
                            const SetFillerSkipSubreleaseLongInterval& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetReleasePartialAllocPages {
  bool value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetReleasePartialAllocPages& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetHpaaSubrelease {
  bool value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetHpaaSubrelease& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetReleaseSucceeds {
  bool value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetReleaseSucceeds& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetHugeRegionDemandBasedRelease {
  bool value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink,
                            const SetHugeRegionDemandBasedRelease& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetHugeRegionAdaptiveRelease {
  bool value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetHugeRegionAdaptiveRelease& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetBackAllocations {
  bool value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetBackAllocations& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetBackSizeThresholdBytes {
  int32_t value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetBackSizeThresholdBytes& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct ResetSubreleaseIntervals {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const ResetSubreleaseIntervals& r) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetEnableUnfilteredCollapse {
  bool value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetEnableUnfilteredCollapse& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetReleaseMaxColdPages {
  bool value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetReleaseMaxColdPages& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct Instruction;

template <typename Sink>
void AbslStringify(Sink& sink, const Instruction& i);

struct ReentrantSubprogram {
  std::vector<Instruction> subprogram;
};

using ParamOp = std::variant<
    ResetSubreleaseIntervals, SetFillerSkipSubreleaseShortInterval,
    SetFillerSkipSubreleaseLongInterval, SetReleasePartialAllocPages,
    SetHpaaSubrelease, SetReleaseSucceeds, SetHugeRegionDemandBasedRelease,
    SetHugeRegionAdaptiveRelease, SetBackAllocations, SetBackSizeThresholdBytes,
    ReentrantSubprogram, SetEnableUnfilteredCollapse, SetReleaseMaxColdPages>;

template <typename Sink>
void AbslStringify(Sink& sink, const ParamOp& p) { __builtin_trap() /* STUB: not implemented */; }

struct ChangeParam {
  ParamOp op;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const ChangeParam& c) { __builtin_trap() /* STUB: not implemented */; }
};

using InstructionVariant =
    std::variant<Alloc, Dealloc, ReleasePages, ReleasePagesBreakingHugepages,
                 GatherStatsPbtxt, PrintStats, GatherAndCheckStats,
                 ChangeParam>;

template <typename Sink>
void AbslStringify(Sink& sink, const InstructionVariant& v) { __builtin_trap() /* STUB: not implemented */; }

struct Instruction {
  InstructionVariant instr;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Instruction& i) { __builtin_trap() /* STUB: not implemented */; }
};

template <typename Sink>
void AbslStringify(Sink& sink, const ReentrantSubprogram& r) { __builtin_trap() /* STUB: not implemented */; }

void FuzzHPAA(FuzzHugePageAwareAllocatorOptions fuzz_options,
              const std::vector<Instruction>& instructions) { __builtin_trap() /* STUB: not implemented */; }

auto AnyDuration() { __builtin_trap() /* STUB: not implemented */; }

auto AnyPositiveDuration() { __builtin_trap() /* STUB: not implemented */; }

auto GetHPAADomain() { __builtin_trap() /* STUB: not implemented */; }

fuzztest::Domain<Instruction> GetInstructionDomain(int depth);

fuzztest::Domain<ChangeParam> GetChangeParamDomain(int depth) { __builtin_trap() /* STUB: not implemented */; }

fuzztest::Domain<Instruction> GetInstructionDomain(int depth) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(HugePageAwareAllocatorTest, FuzzHPAA)
    .WithDomains(GetHPAADomain(),
                 fuzztest::VectorOf(GetInstructionDomain(/*depth=*/5)));

TEST(HugePageAwareAllocatorTest, FuzzHPAARegression) {
  FuzzHugePageAwareAllocatorOptions options;
  options.tag = MemoryTag::kNormal;
  options.use_huge_region_more_often =
      HugeRegionUsageOption::kUseForAllLargeAllocs;

  std::vector<Instruction> instructions;
  instructions.push_back(Instruction{Alloc{
      .length = 255,
      .num_objects = 8025,
      .alignment = 255,
      .use_aligned = true,
      .dense = true,
  }});

  FuzzHPAA(options, instructions);
}

TEST(HugePageAwareAllocatorTest, FuzzHPAARegression2) {
  FuzzHugePageAwareAllocatorOptions options;
  options.tag = MemoryTag::kCold;
  options.use_huge_region_more_often =
      HugeRegionUsageOption::kUseForAllLargeAllocs;

  std::vector<Instruction> instructions;
  instructions.push_back(Instruction{Alloc{
      .length = 255,
      .num_objects = 31615,
      .alignment = 255,
      .use_aligned = true,
      .dense = false,
  }});

  FuzzHPAA(options, instructions);
}

TEST(HugePageAwareAllocatorTest, b471822138) {
  FuzzHPAA(
      FuzzHugePageAwareAllocatorOptions{
          .tag = MemoryTag::kNormalP0,
          .use_huge_region_more_often = HugeRegionUsageOption::kDefault},
      {Instruction{.instr = Alloc{.length = 15576967129319913528ULL,
                                  .num_objects = 1,
                                  .alignment = 18446744073709551615ULL,
                                  .use_aligned = false,
                                  .dense = false}},
       Instruction{.instr = Alloc{.length = 9223372036854775807ULL,
                                  .num_objects = 0,
                                  .alignment = 1,
                                  .use_aligned = false,
                                  .dense = false}},
       Instruction{.instr = GatherStatsPbtxt{}},
       Instruction{.instr = PrintStats{.everything = true}},
       Instruction{.instr = Dealloc{.index = 18446744073709551615ULL}},
       Instruction{.instr = PrintStats{.everything = true}},
       Instruction{.instr = ReleasePagesBreakingHugepages{
                       .desired = 18446744073709551615ULL,
                       .soft_limit_exceeded = true}}});
}

TEST(HugePageAwareAllocatorTest, b470332457) {
  // Regression found in b/470332457.
  FuzzHPAA(
      FuzzHugePageAwareAllocatorOptions{
          .tag = MemoryTag::kNormalP1,
          .use_huge_region_more_often =
              HugeRegionUsageOption::kUseForAllLargeAllocs},
      {Instruction{.instr = GatherStatsPbtxt{}},
       Instruction{.instr = PrintStats{.everything = false}},
       Instruction{
           .instr = ChangeParam{.op =
                                    SetFillerSkipSubreleaseLongInterval{
                                        .duration_ns = 7795569869804108969}}},
       Instruction{.instr = ReleasePages{.desired = 9223372036854775807,
                                         .release_memory_to_system = false}}});
}

TEST(HugePageAwareAllocatorTest, b509249056) {
  FuzzHPAA(
      FuzzHugePageAwareAllocatorOptions{
          .tag = static_cast<tcmalloc::tcmalloc_internal::MemoryTag>(4),
          .use_huge_region_more_often =
              static_cast<tcmalloc::tcmalloc_internal::HugeRegionUsageOption>(
                  0)},
      {Instruction{ChangeParam{ReentrantSubprogram{
           {Instruction{ReleasePagesBreakingHugepages{1, false}}}}}},
       Instruction{Alloc{15576967129319913528ULL, 1, 18446744073709551615ULL,
                         false, false}},
       Instruction{Alloc{9223372036854775807ULL, 0, 9223372036854775809ULL,
                         false, false}},
       Instruction{GatherStatsPbtxt{}}, Instruction{PrintStats{true}},
       Instruction{Dealloc{18446744073709551615ULL}},
       Instruction{
           ReleasePagesBreakingHugepages{18446744073709551615ULL, true}}});
}

TEST(HugePageAwareAllocatorTest, PrinterTest) {
  Alloc a{.length = 15576967129319913528ULL,
          .num_objects = 1,
          .alignment = 18446744073709551615ULL,
          .use_aligned = false,
          .dense = true};
  EXPECT_EQ(
      absl::StrCat(a),
      "Alloc{.length=15576967129319913528, .num_objects=1, "
      ".alignment=18446744073709551615, .use_aligned=false, .dense=true}");

  Dealloc d{.index = 18446744073709551615ULL};
  EXPECT_EQ(absl::StrCat(d), "Dealloc{.index=18446744073709551615}");

  Instruction i{Alloc{1, 2, 3, true, false}};
  EXPECT_EQ(absl::StrCat(i),
            "Instruction{.instr=Alloc{.length=1, .num_objects=2, .alignment=3, "
            ".use_aligned=true, .dense=false}}");

  ReentrantSubprogram r{{Instruction{Dealloc{5}}}};
  EXPECT_EQ(absl::StrCat(r),
            "ReentrantSubprogram{.subprogram={Instruction{.instr=Dealloc{."
            "index=5}}}}");
}

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal
