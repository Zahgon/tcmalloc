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

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "absl/container/flat_hash_map.h"
#include "absl/container/inlined_vector.h"
#include "absl/strings/match.h"
#include "absl/strings/str_format.h"
#include "absl/strings/string_view.h"
#include "tcmalloc/common.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/parameter_accessors.h"
#include "tcmalloc/malloc_extension.h"
#include "tcmalloc/testing/testutil.h"

namespace tcmalloc {
namespace {

using tcmalloc_internal::kHugePageSize;
using tcmalloc_internal::kPageSize;
using ::testing::ContainsRegex;
using ::testing::HasSubstr;

void DumpHeapStats(absl::string_view label) { __builtin_trap() /* STUB: not implemented */; }

// Fixture for friend access to MallocExtension.
class LimitTest : public ::testing::Test {
 protected:
  LimitTest() { __builtin_trap() /* STUB: not implemented */; }

  void LimitChangeTriggersReleaseLargeAllocs();
  void LimitChangeTriggersReleaseSmallAllocs();
  void LimitRespected();
  void ExceedingSoftLimitDoesntCrashWithHardLimit();

  void ReleaseMemory() { __builtin_trap() /* STUB: not implemented */; }

  size_t GetLimit(MallocExtension::LimitKind limit_kind) { __builtin_trap() /* STUB: not implemented */; }

  // avoid fragmentation in local caches
  void* malloc_pages(size_t bytes) { __builtin_trap() /* STUB: not implemented */; }

  size_t physical_memory_used() { __builtin_trap() /* STUB: not implemented */; }

  // Returns a human-readable stats representation.  This is backed by
  // stats_buffer_, to avoid allocating while potentially under a memory limit.
  absl::string_view GetStats() { __builtin_trap() /* STUB: not implemented */; }

  // Returns a pbtxt-based stats representation.  This is backed by
  // stats_pbtxt_, to avoid allocating while potentially under a memory limit.
  absl::string_view GetStatsInPbTxt() { __builtin_trap() /* STUB: not implemented */; }

  std::string stats_buffer_;
  std::string stats_pbtxt_;
};

using LimitDeathTest = LimitTest;

TEST_F(LimitTest, LimitZeroMeansNoLimit) {
  MallocExtension::SetMemoryLimit(0, MallocExtension::LimitKind::kSoft);
  MallocExtension::SetMemoryLimit(0, MallocExtension::LimitKind::kHard);

  void* ptr = ::operator new(10000);  // Should allocate memory fine.
  ::operator delete(ptr);
}

void LimitTest::LimitRespected() { __builtin_trap() /* STUB: not implemented */; }

TEST_F(LimitTest, LimitRespected) {
  // Run the test in a separate subprocess, so it doesn't interfere with other
  // tests.
  EXPECT_EXIT(LimitRespected(), testing::ExitedWithCode(0), "");
}

TEST_F(LimitTest, HardLimitZeroEqNoLimit) {
  MallocExtension::SetMemoryLimit(0, MallocExtension::LimitKind::kHard);

  // Setting limit to 0 implies no limit. Verify we can still allocate.
  ::operator delete(::operator new(1 << 20));
}

TEST_F(LimitDeathTest, HardLimitRespected) {
  static const size_t kLim = 400 << 20;
  MallocExtension::SetMemoryLimit(kLim, MallocExtension::LimitKind::kHard);

  absl::string_view statsBuf = GetStats();
  absl::string_view statsPbtxt = GetStatsInPbTxt();

  // Avoid gmock matchers, as they require a std::string which may allocate.
  char buf[512];
  absl::SNPrintF(buf, sizeof(buf), "PARAMETER hard_usage_limit_bytes %u", kLim);
  EXPECT_TRUE(absl::StrContains(statsBuf, buf)) << statsBuf;

  absl::SNPrintF(buf, sizeof(buf), "hard_usage_limit_bytes: %u", kLim);
  EXPECT_TRUE(absl::StrContains(statsPbtxt, buf)) << statsPbtxt;

  ASSERT_DEATH(malloc_pages(400 << 20), "limit");

  MallocExtension::SetMemoryLimit(std::numeric_limits<size_t>::max(),
                                  MallocExtension::LimitKind::kHard);
}

TEST_F(LimitDeathTest, HardLimitRespectsNoSubrelease) {
  static const size_t kLim = 300 << 20;
  MallocExtension::SetMemoryLimit(kLim, MallocExtension::LimitKind::kHard);
  TCMalloc_Internal_SetHPAASubrelease(false);
  EXPECT_FALSE(TCMalloc_Internal_GetHPAASubrelease());

  absl::string_view statsBuf = GetStats();
  absl::string_view statsPbtxt = GetStatsInPbTxt();

  char buf[512];
  absl::SNPrintF(buf, sizeof(buf), "PARAMETER hard_usage_limit_bytes %u", kLim);
  EXPECT_THAT(statsBuf, HasSubstr(buf));

  absl::SNPrintF(buf, sizeof(buf), "hard_usage_limit_bytes: %u", kLim);
  EXPECT_THAT(statsPbtxt, HasSubstr(buf));

  ASSERT_DEATH(
      []() {
        // Allocate a bunch of medium objects, free half of them to cause some
        // fragmentation, then allocate some large objects. If we subrelease we
        // could stay under our hard limit, but if we don't then we should go
        // over.
        std::vector<void*> ptrs;
        constexpr size_t kNumMediumObjs = 400;
        constexpr size_t kNumLargeObjs = 200;
        for (size_t i = 0; i < kNumMediumObjs; i++) {
          ptrs.push_back(::operator new(512 << 10));
        }
        DumpHeapStats("after allocating medium objects");
        for (size_t i = 0; i < ptrs.size(); i++) {
          if (i % 2) continue;
          ::operator delete(ptrs[i]);
          ptrs[i] = static_cast<void*>(nullptr);
        }
        DumpHeapStats("after freeing half of medium objects");
        for (size_t i = 0; i < kNumLargeObjs; i++) {
          ptrs.push_back(::operator new(1 << 20));
        }
        DumpHeapStats("after allocating large objects");
        while (!ptrs.empty()) {
          ::operator delete(ptrs.back());
          ptrs.pop_back();
        }
        DumpHeapStats("after freeing all objects");
      }(),
      "limit");
  MallocExtension::SetMemoryLimit(std::numeric_limits<size_t>::max(),
                                  MallocExtension::LimitKind::kHard);
}

// Tests interactions between the lifetime-based allocator and memory limits.
// Since memory limits are global for the entire test binary, we need to run
// this against the main allocator instead of our own instance.
TEST_F(LimitTest, LifetimeAllocatorPath) {
  // Enable subrelease and cause the allocator to eagerly release all memory.
  bool previous_subrelease = TCMalloc_Internal_GetHPAASubrelease();
  TCMalloc_Internal_SetHPAASubrelease(true);
  EXPECT_TRUE(TCMalloc_Internal_GetHPAASubrelease());
  MallocExtension::SetMemoryLimit(0, MallocExtension::LimitKind::kSoft);

  // This will cause a donation that will be immediately subreleased because of
  // the memory limit. This catches a problem in the allocation path where the
  // allocator assumed that donated allocations will stay donated until the
  // allocation has finished.
  void* ptr = ::operator new(1544 * 1024);  // Slightly larger than 1.5 MiB
  ::operator delete(ptr);

  TCMalloc_Internal_SetHPAASubrelease(previous_subrelease);
}

void LimitTest::LimitChangeTriggersReleaseSmallAllocs() { __builtin_trap() /* STUB: not implemented */; }

TEST_F(LimitTest, LimitChangeTriggersReleaseSmallAllocs) {
  // Run the test in a separate subprocess, so it doesn't interfere with other
  // tests.
  EXPECT_EXIT(LimitChangeTriggersReleaseSmallAllocs(),
              testing::ExitedWithCode(0), "");
}

void LimitTest::LimitChangeTriggersReleaseLargeAllocs() { __builtin_trap() /* STUB: not implemented */; }

TEST_F(LimitTest, LimitChangeTriggersReleaseLargeAllocs) {
  // Run the test in a separate subprocess, so it doesn't interfere with other
  // tests.
  EXPECT_EXIT(LimitChangeTriggersReleaseLargeAllocs(),
              testing::ExitedWithCode(0), "");
}

void LimitTest::ExceedingSoftLimitDoesntCrashWithHardLimit() { __builtin_trap() /* STUB: not implemented */; }

TEST_F(LimitTest, ExceedingSoftLimitDoesntCrashWithHardLimit) {
  // Run the test in a separate subprocess, so it doesn't interfere with other
  // tests.
  EXPECT_EXIT(ExceedingSoftLimitDoesntCrashWithHardLimit(),
              testing::ExitedWithCode(0), "");
}

}  // namespace
}  // namespace tcmalloc
