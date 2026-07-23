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
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "absl/container/flat_hash_map.h"
#include "absl/container/flat_hash_set.h"
#include "absl/log/check.h"
#include "absl/status/status.h"
#include "absl/strings/str_cat.h"
#include "absl/strings/str_format.h"
#include "absl/strings/string_view.h"
#include "absl/time/time.h"
#include "tcmalloc/common.h"
#include "tcmalloc/huge_cache.h"
#include "tcmalloc/huge_page_filler.h"
#include "tcmalloc/huge_page_subrelease.h"
#include "tcmalloc/huge_pages.h"
#include "tcmalloc/internal/allocation_guard.h"
#include "tcmalloc/internal/clock.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/scoped_allow_allocation.h"
#include "tcmalloc/internal/memory_tag.h"
#include "tcmalloc/internal/pageflags.h"
#include "tcmalloc/internal/range_tracker.h"
#include "tcmalloc/internal/residency.h"
#include "tcmalloc/internal/system_allocator.h"
#include "tcmalloc/pages.h"
#include "tcmalloc/span.h"
#include "tcmalloc/stats.h"

namespace tcmalloc::tcmalloc_internal {
namespace {

using testing::HasSubstr;

// As we read the fuzzer input, we update these variables to control global
// state.
int64_t fake_clock = 0;
bool unback_success = true;
bool collapse_success = true;
int collapse_latency = 0;
int error_number = 0;
std::optional<bool> is_hugepage_backed = true;
Bitmap<kMaxResidencyBits> unbacked_bitmap;
Bitmap<kMaxResidencyBits> swapped_bitmap;

int64_t mock_clock() { __builtin_trap() /* STUB: not implemented */; }

double freq() { __builtin_trap() /* STUB: not implemented */; }

absl::flat_hash_set<PageId>& ReleasedPages() { __builtin_trap() /* STUB: not implemented */; }

Bitmap<kMaxResidencyBits> GetBitmap(int value) { __builtin_trap() /* STUB: not implemented */; }

class MockUnback final : public MemoryModifyFunction {
 public:
  [[nodiscard]] MemoryModifyStatus operator()(Range r) override { __builtin_trap() /* STUB: not implemented */; }

  std::function<void()> release_callback_;
};

class MockSetAnonVmaName final : public MemoryTagFunction {
 public:
  void operator()(Range r, std::optional<absl::string_view> name) override { __builtin_trap() /* STUB: not implemented */; }
};

class FakePageFlags : public PageFlagsBase {
 public:
  FakePageFlags() = default;
  std::optional<PageStats> Get(const void* addr, size_t size) override { __builtin_trap() /* STUB: not implemented */; }

  PageFlagsBitmaps GetSinglePageBitmaps(const void* addr) override { __builtin_trap() /* STUB: not implemented */; }

  std::optional<bool> IsHugepageBacked(const void* addr) override { __builtin_trap() /* STUB: not implemented */; }
};

class FakeResidency : public Residency {
 public:
  FakeResidency() = default;
  std::optional<Info> Get(const void* addr, size_t size) override { __builtin_trap() /* STUB: not implemented */; };

  SinglePageBitmaps GetUnbackedAndSwappedBitmaps(const void* addr) override { __builtin_trap() /* STUB: not implemented */; };

  const size_t kHardwarePagesInHugePage = kHugePageSize / kPageSize;
  size_t GetHardwarePagesInHugePage() const override { __builtin_trap() /* STUB: not implemented */; };

 private:
  absl::flat_hash_map<const void*, SinglePageBitmaps> residency_bitmaps_;
};

class MockCollapse final : public MemoryModifyFunction {
 public:
  [[nodiscard]] MemoryModifyStatus operator()(Range r) override { __builtin_trap() /* STUB: not implemented */; }

  std::function<void()> release_callback_;
};

struct Allocate {
  uint16_t length;
  uint32_t num_objects;
  bool density_dense;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Allocate& a) { __builtin_trap() /* STUB: not implemented */; }
};

struct Deallocate {
  uint32_t tracker_index;
  uint32_t alloc_index;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Deallocate& d) { __builtin_trap() /* STUB: not implemented */; }
};

struct Release {
  bool hit_limit;
  bool use_peak_interval;
  absl::Duration peak_interval;
  absl::Duration short_interval;
  absl::Duration long_interval;
  uint16_t desired_pages;
  bool release_partial_allocs;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const Release& r) { __builtin_trap() /* STUB: not implemented */; }
};

struct AdvanceClock {
  absl::Duration amount;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const AdvanceClock& a) { __builtin_trap() /* STUB: not implemented */; }
};

struct ToggleUnback {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const ToggleUnback&) { __builtin_trap() /* STUB: not implemented */; }
};

struct GatherStats {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const GatherStats&) { __builtin_trap() /* STUB: not implemented */; }
};

struct ModelTail {
  uint16_t length;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const ModelTail& m) { __builtin_trap() /* STUB: not implemented */; }
};

struct MemoryLimitHitRelease {
  uint16_t desired;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const MemoryLimitHitRelease& m) { __builtin_trap() /* STUB: not implemented */; }
};

struct GatherStatsPbtxt {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const GatherStatsPbtxt&) { __builtin_trap() /* STUB: not implemented */; }
};

struct GatherSpanStats {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const GatherSpanStats&) { __builtin_trap() /* STUB: not implemented */; }
};

struct TreatTrackers {
  bool enable_collapse;
  bool use_userspace_collapse_heuristics;
  bool enable_unfiltered_collapse;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const TreatTrackers& t) { __builtin_trap() /* STUB: not implemented */; }
};

struct UpdateBitmaps {
  bool hugepage_backed_set;
  bool hugepage_backed_val;
  uint16_t unbacked_bitmap_val;
  uint16_t swapped_bitmap_val;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const UpdateBitmaps& u) { __builtin_trap() /* STUB: not implemented */; }
};

struct ToggleCollapseSuccess {
  template <typename Sink>
  friend void AbslStringify(Sink& sink, const ToggleCollapseSuccess&) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetErrorNumber {
  uint8_t error_type;
  uint32_t raw_value;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetErrorNumber& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct SetCollapseLatency {
  absl::Duration latency;

  template <typename Sink>
  friend void AbslStringify(Sink& sink, const SetCollapseLatency& s) { __builtin_trap() /* STUB: not implemented */; }
};

struct Instruction;

struct ReentrantSubprogram {
  std::vector<Instruction> subprogram;
};

using InstructionVariant =
    std::variant<Allocate, Deallocate, Release, AdvanceClock, ToggleUnback,
                 GatherStats, ModelTail, MemoryLimitHitRelease,
                 GatherStatsPbtxt, GatherSpanStats, TreatTrackers,
                 UpdateBitmaps, ToggleCollapseSuccess, SetErrorNumber,
                 SetCollapseLatency, ReentrantSubprogram>;

struct Instruction {
  InstructionVariant instr;

  template <typename T, typename = std::enable_if_t<
                            !std::is_same_v<std::decay_t<T>, Instruction> &&
                            std::is_constructible_v<InstructionVariant, T>>>
  // NOLINTNEXTLINE(google-explicit-constructor)
  Instruction(T&& t) : instr(std::forward<T>(t)) { __builtin_trap() /* STUB: not implemented */; }

  Instruction() = default;
};

template <typename Sink>
void AbslStringify(Sink& sink, const InstructionVariant& v) { __builtin_trap() /* STUB: not implemented */; }

template <typename Sink>
void AbslStringify(Sink& sink, const Instruction& i) { __builtin_trap() /* STUB: not implemented */; }

template <typename Sink>
void AbslStringify(Sink& sink, const ReentrantSubprogram& r) { __builtin_trap() /* STUB: not implemented */; }

void FuzzFiller(const std::vector<Instruction>& instructions,
                SubreleaseUnbackedMode subrelease_unbacked_mode) { __builtin_trap() /* STUB: not implemented */; }

auto NonNegativeDurationDomain() { __builtin_trap() /* STUB: not implemented */; }

fuzztest::Domain<Instruction> GetInstructionDomain(int depth) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(HugePageFillerTest, FuzzFiller)
    .WithDomains(fuzztest::VectorOf(GetInstructionDomain(5)).WithMaxSize(20000),
                 fuzztest::ElementOf({SubreleaseUnbackedMode::kDisabled,
                                      SubreleaseUnbackedMode::kEnabled}));

TEST(HugePageFillerTest, b510326948) {
  FuzzFiller(
      {SetCollapseLatency{.latency = absl::Nanoseconds(9223372036854775807)},
       SetErrorNumber{.error_type = 115},
       UpdateBitmaps{.hugepage_backed_set = false,
                     .hugepage_backed_val = false,
                     .unbacked_bitmap_val = 65535,
                     .swapped_bitmap_val = 1},
       UpdateBitmaps{.hugepage_backed_set = true,
                     .hugepage_backed_val = false,
                     .unbacked_bitmap_val = 1,
                     .swapped_bitmap_val = 1},
       ToggleCollapseSuccess{},
       Allocate{
           .length = 32767, .num_objects = 2147483647, .density_dense = false},
       TreatTrackers{.enable_collapse = true,
                     .use_userspace_collapse_heuristics = false,
                     .enable_unfiltered_collapse = false},
       Deallocate{.tracker_index = 2147483647, .alloc_index = 2147483647},
       ModelTail{.length = 4096},
       Allocate{
           .length = 40147, .num_objects = 2790469646, .density_dense = true},
       Allocate{.length = 65535, .num_objects = 1, .density_dense = false},
       Allocate{
           .length = 65535, .num_objects = 4294967295, .density_dense = false},
       Allocate{.length = 41298, .num_objects = 1, .density_dense = false},
       Allocate{
           .length = 24021, .num_objects = 2147483647, .density_dense = true},
       SetCollapseLatency{.latency = absl::ZeroDuration()},
       ModelTail{.length = 0},
       ToggleUnback{},
       AdvanceClock{.amount = absl::Nanoseconds(1237243357567017495)},
       ModelTail{.length = 31734},
       SetCollapseLatency{.latency = absl::Nanoseconds(1)},
       GatherStats{}},
      SubreleaseUnbackedMode::kEnabled);
}

TEST(
    HugePageFillerTest,
    Regression_clusterfuzz_testcase_minimized_huge_page_filler_fuzz_5161409228701696_test) {
  FuzzFiller(
      {
#include "tcmalloc/testdata/huge_page_filler_fuzz/clusterfuzz_testcase_minimized_huge_page_filler_fuzz_5161409228701696_test.inc"
      },
      SubreleaseUnbackedMode::kDisabled);
}

TEST(
    HugePageFillerTest,
    Regression_clusterfuzz_testcase_minimized_huge_page_filler_fuzz_5516474505363456_test) {
  FuzzFiller(
      {
          Allocate{.length = 1, .num_objects = 1, .density_dense = false},
          Allocate{.length = 1, .num_objects = 4431, .density_dense = false},
          TreatTrackers{.enable_collapse = true,
                        .use_userspace_collapse_heuristics = false,
                        .enable_unfiltered_collapse = true},
          SetCollapseLatency{.latency = absl::ZeroDuration()},
          Allocate{.length = 255, .num_objects = 19968, .density_dense = true},
          Deallocate{.tracker_index = 217, .alloc_index = 286},
          Allocate{.length = 1, .num_objects = 1, .density_dense = false},
      },
      SubreleaseUnbackedMode::kEnabled);
}

TEST(
    HugePageFillerTest,
    Regression_clusterfuzz_testcase_minimized_huge_page_filler_fuzz_6053674183688192_test) {
  FuzzFiller(
      {
#include "tcmalloc/testdata/huge_page_filler_fuzz/clusterfuzz_testcase_minimized_huge_page_filler_fuzz_6053674183688192_test.inc"
      },
      SubreleaseUnbackedMode::kDisabled);
}

TEST(
    HugePageFillerTest,
    Regression_clusterfuzz_testcase_minimized_huge_page_filler_fuzz_6159120802381824) {
  FuzzFiller(
      {
          SetErrorNumber{.error_type = 0, .raw_value = 1644167168},
          ToggleUnback{},
          Allocate{.length = 1, .num_objects = 7680, .density_dense = false},
          TreatTrackers{.enable_collapse = true,
                        .use_userspace_collapse_heuristics = false,
                        .enable_unfiltered_collapse = true},
          TreatTrackers{.enable_collapse = false,
                        .use_userspace_collapse_heuristics = false,
                        .enable_unfiltered_collapse = false},
      },
      SubreleaseUnbackedMode::kEnabled);
}

TEST(
    HugePageFillerTest,
    Regression_clusterfuzz_testcase_minimized_huge_page_filler_fuzz_6512022070886400_test) {
  FuzzFiller(
      {
          TreatTrackers{.enable_collapse = false,
                        .use_userspace_collapse_heuristics = false,
                        .enable_unfiltered_collapse = false},
          SetErrorNumber{.error_type = 0, .raw_value = 2483028032},
          Deallocate{.tracker_index = 0, .alloc_index = 255},
          Allocate{.length = 255, .num_objects = 128, .density_dense = false},
          Allocate{.length = 255, .num_objects = 529, .density_dense = true},
      },
      SubreleaseUnbackedMode::kDisabled);
}

TEST(
    HugePageFillerTest,
    Regression_clusterfuzz_testcase_minimized_huge_page_filler_fuzz_6622985612820480) {
  FuzzFiller(
      {
#include "tcmalloc/testdata/huge_page_filler_fuzz/clusterfuzz_testcase_minimized_huge_page_filler_fuzz_6622985612820480.inc"
      },
      SubreleaseUnbackedMode::kDisabled);
}

TEST(HugePageFillerTest,
     Regression_crash_869dbc1cdf6a1f79b386adf046c7df32257ef684) {
  FuzzFiller(
      {
          SetErrorNumber{.error_type = 0, .raw_value = 1644167168},
          ToggleUnback{},
          ToggleUnback{},
          Allocate{.length = 1, .num_objects = 1, .density_dense = false},
      },
      SubreleaseUnbackedMode::kDisabled);
}

TEST(HugePageFillerTest,
     Regression_crash_e9f3aa3ad83e808a5588ec529c6cdf00d5d397fc) {
  FuzzFiller(
      {
          GatherSpanStats{},
          GatherSpanStats{},
          Allocate{.length = 255, .num_objects = 5841, .density_dense = false},
          Allocate{.length = 1, .num_objects = 202, .density_dense = false},
          Allocate{.length = 203, .num_objects = 1, .density_dense = false},
          UpdateBitmaps{.hugepage_backed_set = true,
                        .hugepage_backed_val = true,
                        .unbacked_bitmap_val = 0,
                        .swapped_bitmap_val = 0},
          UpdateBitmaps{.hugepage_backed_set = true,
                        .hugepage_backed_val = true,
                        .unbacked_bitmap_val = 0,
                        .swapped_bitmap_val = 0},
          UpdateBitmaps{.hugepage_backed_set = true,
                        .hugepage_backed_val = true,
                        .unbacked_bitmap_val = 0,
                        .swapped_bitmap_val = 0},
          UpdateBitmaps{.hugepage_backed_set = true,
                        .hugepage_backed_val = true,
                        .unbacked_bitmap_val = 0,
                        .swapped_bitmap_val = 0},
          UpdateBitmaps{.hugepage_backed_set = true,
                        .hugepage_backed_val = true,
                        .unbacked_bitmap_val = 0,
                        .swapped_bitmap_val = 0},
          UpdateBitmaps{.hugepage_backed_set = true,
                        .hugepage_backed_val = true,
                        .unbacked_bitmap_val = 0,
                        .swapped_bitmap_val = 0},
          UpdateBitmaps{.hugepage_backed_set = false,
                        .hugepage_backed_val = false,
                        .unbacked_bitmap_val = 0,
                        .swapped_bitmap_val = 448},
          SetErrorNumber{.error_type = 1, .raw_value = 23901},
      },
      SubreleaseUnbackedMode::kDisabled);
}

TEST(HugePageFillerTest, Regression_testcase_6686265543557120) {
  FuzzFiller(
      {
          TreatTrackers{.enable_collapse = false,
                        .use_userspace_collapse_heuristics = true,
                        .enable_unfiltered_collapse = false},
          ModelTail{.length = 255},
          Release{.hit_limit = false,
                  .use_peak_interval = false,
                  .peak_interval = absl::ZeroDuration(),
                  .short_interval = absl::Seconds(158),
                  .long_interval = absl::Seconds(200),
                  .desired_pages = 2050,
                  .release_partial_allocs = false},
          Allocate{.length = 255, .num_objects = 4145, .density_dense = false},
          UpdateBitmaps{.hugepage_backed_set = false,
                        .hugepage_backed_val = false,
                        .unbacked_bitmap_val = 72,
                        .swapped_bitmap_val = 333},
          Deallocate{.tracker_index = 8241, .alloc_index = 2685},
      },
      SubreleaseUnbackedMode::kDisabled);
}

TEST(HugePageFillerTest, b510325622) {
  FuzzFiller(
      {SetCollapseLatency{.latency = absl::Nanoseconds(1229275970250789748)},
       Release{.hit_limit = true,
               .use_peak_interval = false,
               .peak_interval = absl::Nanoseconds(1),
               .short_interval = absl::ZeroDuration(),
               .long_interval = absl::Nanoseconds(1),
               .desired_pages = 1,
               .release_partial_allocs = true},
       MemoryLimitHitRelease{.desired = 15389},
       UpdateBitmaps{.hugepage_backed_set = true,
                     .hugepage_backed_val = false,
                     .unbacked_bitmap_val = 65533,
                     .swapped_bitmap_val = 32767},
       SetCollapseLatency{.latency = absl::Nanoseconds(1876442616651942554)},
       Allocate{.length = 65535, .num_objects = 0, .density_dense = true},
       Allocate{
           .length = 22787, .num_objects = 2147483647, .density_dense = true},
       SetCollapseLatency{.latency = absl::ZeroDuration()},
       SetCollapseLatency{.latency = absl::Nanoseconds(1997603242660686471)},
       Release{.hit_limit = false,
               .use_peak_interval = true,
               .peak_interval = absl::ZeroDuration(),
               .short_interval = absl::ZeroDuration(),
               .long_interval = absl::ZeroDuration(),
               .desired_pages = 1,
               .release_partial_allocs = true},
       Allocate{.length = 0, .num_objects = 1, .density_dense = false},
       TreatTrackers{.enable_collapse = true,
                     .use_userspace_collapse_heuristics = true,
                     .enable_unfiltered_collapse = true},
       Deallocate{.tracker_index = 4294967295, .alloc_index = 0},
       GatherStatsPbtxt{}},
      SubreleaseUnbackedMode::kDisabled);
}

TEST(HugePageFillerTest, DepthDependentDeallocate) {
  FuzzFiller(
      {Allocate{.length = 65535, .num_objects = 1, .density_dense = true},
       ReentrantSubprogram{.subprogram = {Deallocate{
                               .tracker_index = 4294967295, .alloc_index = 1}}},
       GatherSpanStats{},
       TreatTrackers{.enable_collapse = true,
                     .use_userspace_collapse_heuristics = false,
                     .enable_unfiltered_collapse = true}},
      SubreleaseUnbackedMode::kDisabled);
}

TEST(HugePageFillerTest, ConcurrentTreatmentInterferenceStress) {
  std::vector<Instruction> instructions;
  instructions.push_back(UpdateBitmaps{
      .hugepage_backed_set = true,
      .hugepage_backed_val = false,
      .unbacked_bitmap_val = 0,
      .swapped_bitmap_val = 0,
  });

  const size_t half_hp = kPagesPerHugePage.raw_num() / 2;

  // 1. Allocate 47 trackers, full, 4 objects each
  for (int i = 0; i < 47; ++i) {
    instructions.push_back(Allocate{
        .length = static_cast<uint16_t>(half_hp),
        .num_objects = 2,
        .density_dense = false,
    });
    instructions.push_back(Allocate{
        .length = static_cast<uint16_t>(half_hp),
        .num_objects = 2,
        .density_dense = false,
    });
  }

  // 2. Allocate Tracker 48 (X), 1 object, partial (size = half_hp)
  // X is at index 47 in trackers vector.
  // X is the 48th contributed tracker, so it will be sampled by RNG.
  instructions.push_back(Allocate{
      .length = static_cast<uint16_t>(half_hp),
      .num_objects = 1,
      .density_dense = false,
  });

  // 3. Fill X. Allocating half_hp will reuse X (since it has half_hp free).
  // X becomes full with 3 objects.
  instructions.push_back(Allocate{
      .length = static_cast<uint16_t>(half_hp),
      .num_objects = 2,
      .density_dense = false,
  });

  // 4. Allocate Trackers 49..64 (16 trackers), full, 4 objects each
  for (int i = 0; i < 16; ++i) {
    instructions.push_back(Allocate{
        .length = static_cast<uint16_t>(half_hp),
        .num_objects = 2,
        .density_dense = false,
    });
    instructions.push_back(Allocate{
        .length = static_cast<uint16_t>(half_hp),
        .num_objects = 2,
        .density_dense = false,
    });
  }

  // 5. Allocate Tracker 65, partial, 4 objects
  instructions.push_back(Allocate{
      .length = static_cast<uint16_t>(half_hp),
      .num_objects = 4,
      .density_dense = false,
  });

  // Advance clock to make X eligible for scan (elapsed > 5 minutes)
  instructions.push_back(AdvanceClock{
      .amount = absl::Minutes(10),
  });

  // Queue reentrant deallocation of X (index 47) during collapse.
  // X has 2 allocations, so we must deallocate both to free it.
  instructions.push_back(
      ReentrantSubprogram{.subprogram = {Deallocate{
                                             .tracker_index = 47,
                                             .alloc_index = 0,
                                         },
                                         Deallocate{
                                             .tracker_index = 47,
                                             .alloc_index = 0,
                                         }}});

  instructions.push_back(TreatTrackers{
      .enable_collapse = true,
      .use_userspace_collapse_heuristics = false,
      .enable_unfiltered_collapse = true,
  });

  FuzzFiller(instructions, SubreleaseUnbackedMode::kDisabled);
}

TEST(HugePageFillerTest, SubreleaseUnbackedRegression) {
  FuzzFiller(
      {ModelTail{.length = 0}, GatherStatsPbtxt{},
       TreatTrackers{.enable_collapse = true,
                     .use_userspace_collapse_heuristics = false,
                     .enable_unfiltered_collapse = false},
       SetCollapseLatency{.latency = absl::Nanoseconds(9223372036854775807)},
       ToggleUnback{},
       AdvanceClock{.amount = absl::Nanoseconds(386593854685132995)},
       AdvanceClock{.amount = absl::Nanoseconds(6294226378870810818)},
       ToggleCollapseSuccess{}},
      SubreleaseUnbackedMode::kEnabled);
}

TEST(HugePageFillerTest, InstructionStringify) {
  {
    Instruction inst =
        Allocate{.length = 1, .num_objects = 2, .density_dense = true};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "Allocate{.length=1, .num_objects=2, .density_dense=true}");
    EXPECT_THAT(s, Not(HasSubstr("<MAPPING_FUNCTION>")));
  }
  {
    Instruction inst = Deallocate{.tracker_index = 3, .alloc_index = 4};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "Deallocate{.tracker_index=3, .alloc_index=4}");
    EXPECT_THAT(s, Not(HasSubstr("<MAPPING_FUNCTION>")));
  }
  {
    Instruction inst = AdvanceClock{.amount = absl::Seconds(1)};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "AdvanceClock{.amount=absl::Nanoseconds(1000000000)}");
  }
  {
    Instruction inst = ToggleUnback{};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "ToggleUnback{}");
  }
  {
    Instruction inst = Release{.hit_limit = true,
                               .use_peak_interval = false,
                               .peak_interval = absl::Seconds(1),
                               .short_interval = absl::Seconds(2),
                               .long_interval = absl::Seconds(3),
                               .desired_pages = 4,
                               .release_partial_allocs = true};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s,
              "Release{.hit_limit=true, .use_peak_interval=false, "
              ".peak_interval=absl::Nanoseconds(1000000000), "
              ".short_interval=absl::Nanoseconds(2000000000), "
              ".long_interval=absl::Nanoseconds(3000000000), .desired_pages=4, "
              ".release_partial_allocs=true}");
  }
  {
    Instruction inst = GatherStats{};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "GatherStats{}");
  }
  {
    Instruction inst = ModelTail{.length = 5};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "ModelTail{.length=5}");
  }
  {
    Instruction inst = MemoryLimitHitRelease{.desired = 10};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "MemoryLimitHitRelease{.desired=10}");
  }
  {
    Instruction inst = GatherStatsPbtxt{};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "GatherStatsPbtxt{}");
  }
  {
    Instruction inst = GatherSpanStats{};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "GatherSpanStats{}");
  }
  {
    Instruction inst = TreatTrackers{.enable_collapse = true,
                                     .use_userspace_collapse_heuristics = true,
                                     .enable_unfiltered_collapse = false};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s,
              "TreatTrackers{.enable_collapse=true, "
              ".use_userspace_collapse_heuristics=true, "
              ".enable_unfiltered_collapse=false}");
  }
  {
    Instruction inst = UpdateBitmaps{.hugepage_backed_set = true,
                                     .hugepage_backed_val = false,
                                     .unbacked_bitmap_val = 1,
                                     .swapped_bitmap_val = 2};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(
        s,
        "UpdateBitmaps{.hugepage_backed_set=true, .hugepage_backed_val=false, "
        ".unbacked_bitmap_val=1, .swapped_bitmap_val=2}");
  }
  {
    Instruction inst = ToggleCollapseSuccess{};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "ToggleCollapseSuccess{}");
  }
  {
    Instruction inst = SetErrorNumber{.error_type = 1};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "SetErrorNumber{.error_type=1}");
  }
  {
    Instruction inst = SetCollapseLatency{.latency = absl::Seconds(5)};
    std::string s = absl::StrFormat("%v", inst);
    EXPECT_EQ(s, "SetCollapseLatency{.latency=absl::Nanoseconds(5000000000)}");
  }
}

TEST(HugePageFillerTest, Regression_b525818096) {
  FuzzFiller(
      {
          Allocate{.length = 32767,
                   .num_objects = 3840777803,
                   .density_dense = true},
          UpdateBitmaps{.hugepage_backed_set = false,
                        .hugepage_backed_val = false,
                        .unbacked_bitmap_val = 65535,
                        .swapped_bitmap_val = 49577},
          ReentrantSubprogram{
              .subprogram = {MemoryLimitHitRelease{.desired = 1},
                             Deallocate{.tracker_index = 1322071847,
                                        .alloc_index = 1}}},
          Allocate{.length = 32767,
                   .num_objects = 460278703,
                   .density_dense = false},
          Allocate{
              .length = 5, .num_objects = 3242772467, .density_dense = true},
          UpdateBitmaps{.hugepage_backed_set = true,
                        .hugepage_backed_val = false,
                        .unbacked_bitmap_val = 1,
                        .swapped_bitmap_val = 0},
          TreatTrackers{.enable_collapse = true,
                        .use_userspace_collapse_heuristics = false,
                        .enable_unfiltered_collapse = false},
      },
      SubreleaseUnbackedMode::kDisabled);
}

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal
