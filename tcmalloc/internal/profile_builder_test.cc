// Copyright 2021 The TCMalloc Authors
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

#include "tcmalloc/internal/profile_builder.h"

#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <link.h>
#include <stddef.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#include "tcmalloc/internal/profile.pb.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "absl/base/casts.h"
#include "absl/container/flat_hash_map.h"
#include "absl/container/flat_hash_set.h"
#include "absl/log/check.h"
#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/strings/str_cat.h"
#include "absl/strings/string_view.h"
#include "absl/time/clock.h"
#include "absl/time/time.h"
#include "re2/re2.h"
#include "tcmalloc/internal/environment.h"
#include "tcmalloc/internal/fake_profile.h"
#include "tcmalloc/internal/page_size.h"
#include "tcmalloc/internal/pageflags.h"
#include "tcmalloc/internal/residency.h"
#include "tcmalloc/internal_malloc_extension.h"
#include "tcmalloc/malloc_extension.h"

namespace tcmalloc {
namespace tcmalloc_internal {
namespace {

using ::testing::AnyOf;
using ::testing::Each;
using ::testing::IsSupersetOf;
using ::testing::Key;
using ::testing::Not;
using ::testing::Pair;
using ::testing::SizeIs;
using ::testing::UnorderedElementsAre;

class StubPageFlags final : public PageFlagsBase {
 public:
  StubPageFlags() = default;
  ~StubPageFlags() override = default;
  PageFlagsBitmaps GetSinglePageBitmaps(const void* addr) override { __builtin_trap() /* STUB: not implemented */; }
  std::optional<PageStats> Get(const void* addr, size_t size) override { __builtin_trap() /* STUB: not implemented */; }

  void set_bytes_stale(const void* addr, int stale) { __builtin_trap() /* STUB: not implemented */; }

  void set_bytes_locked(const void* addr, int locked) { __builtin_trap() /* STUB: not implemented */; }

  void set_stale_scan_period(const void* addr, uint64_t seconds_stale) { __builtin_trap() /* STUB: not implemented */; }

  std::optional<bool> IsHugepageBacked(const void* addr) override { __builtin_trap() /* STUB: not implemented */; }

 private:
  absl::flat_hash_map<uintptr_t, int> stale_bytes_;
  absl::flat_hash_map<uintptr_t, int> locked_bytes_;
  uint64_t stale_scan_period_;
};

// Returns the fully resolved path of this program.
std::string RealPath() { __builtin_trap() /* STUB: not implemented */; }

TEST(ProfileBuilderTest, Mappings) {
  ProfileBuilder builder;
  builder.AddCurrentMappings();
  auto profile = std::move(builder).Finalize();

  absl::flat_hash_set<std::string> filenames;
  absl::flat_hash_set<int> mapping_ids;
  for (const auto& mapping : profile->mapping()) {
    const int filename_id = mapping.filename();
    ASSERT_GE(filename_id, 0);
    ASSERT_LT(filename_id, profile->string_table_size());

    const absl::string_view filename = profile->string_table(filename_id);
    filenames.emplace(filename);
    mapping_ids.insert(mapping.id());
  }

  // Check for duplicates in mapping IDs.
  EXPECT_EQ(mapping_ids.size(), profile->mapping_size());
  EXPECT_THAT(filenames, testing::Contains(RealPath()));

  // Ensure that no mapping ID is ID "0".
  EXPECT_THAT(mapping_ids, Not(testing::Contains(0)));
}

TEST(ProfileBuilderTest, LocationTableNoMappings) {
  const uintptr_t kAddress = uintptr_t{0x150};

  ProfileBuilder builder;
  const int loc1 =
      builder.InternLocation(absl::bit_cast<const void*>(kAddress));
  auto profile = std::move(builder).Finalize();

  // There should be no mappings.
  EXPECT_TRUE(profile->mapping().empty());

  // There should be 1 location.
  ASSERT_EQ(profile->location().size(), 1);
  const auto& location = profile->location(0);
  EXPECT_EQ(location.id(), loc1);
  EXPECT_EQ(location.mapping_id(), 0);
  EXPECT_EQ(location.address(), kAddress);
}

TEST(ProfileBuilderTest, DocURL) {
  // Try good and bad URLs.
  constexpr absl::string_view good1 = "http://example.com/foo";
  constexpr absl::string_view good2 = "https://example.com/foo";
  constexpr absl::string_view good3 = "";
  constexpr absl::string_view bad = "example.com/foo";
  for (absl::string_view url : {good1, good2, good3, bad}) {
    ProfileBuilder b;
    absl::Status error = b.SetDocURL(url);
    if (url == bad) {
      EXPECT_FALSE(error.ok()) << url;
    } else {
      EXPECT_TRUE(error.ok()) << url;
    }
  }
}

TEST(ProfileBuilderTest, LocationTable) {
  ProfileBuilder builder;

  // Verify we add mapping information to locations correctly.
  builder.AddMapping(uintptr_t{0x200}, uintptr_t{0x300}, uintptr_t{0x123},
                     "foo.so", "abababab");

  // loc1/loc3 should lack mappings, loc2 should have a mapping.
  const int loc1 =
      builder.InternLocation(absl::bit_cast<const void*>(uintptr_t{0x150}));
  const int loc2 =
      builder.InternLocation(absl::bit_cast<const void*>(uintptr_t{0x250}));
  const int loc3 =
      builder.InternLocation(absl::bit_cast<const void*>(uintptr_t{0x350}));

  auto profile = std::move(builder).Finalize();

  // There should be one mapping.
  ASSERT_EQ(profile->mapping().size(), 1);
  const auto mapping = profile->mapping(0);
  EXPECT_EQ(mapping.memory_start(), 0x200);
  EXPECT_EQ(mapping.memory_limit(), 0x300);
  EXPECT_EQ(mapping.file_offset(), 0x123);
  EXPECT_EQ(profile->string_table(mapping.filename()), "foo.so");
  EXPECT_EQ(profile->string_table(mapping.build_id()), "abababab");

  struct SimpleLocation {
    uint64_t id;
    uint64_t mapping_id;
    uint64_t address;

    bool operator==(const SimpleLocation& rhs) const {
      return std::tie(id, mapping_id, address) ==
             std::tie(rhs.id, rhs.mapping_id, rhs.address);
    }
  };
  std::vector<SimpleLocation> actual;
  for (auto location : profile->location()) {
    SimpleLocation& l = actual.emplace_back();
    l.id = location.id();
    l.mapping_id = location.mapping_id();
    l.address = location.address();
  }
  std::vector<SimpleLocation> expected = {
      {static_cast<uint64_t>(loc1), 0, 0x150},
      {static_cast<uint64_t>(loc2), mapping.id(), 0x250},
      {static_cast<uint64_t>(loc3), 0, 0x350},
  };

  EXPECT_THAT(actual, testing::UnorderedElementsAreArray(expected));
}

TEST(ProfileBuilderTest, StringTable) {
  auto profile = ProfileBuilder().Finalize();

  ASSERT_FALSE(profile->string_table().empty());
  // The first entry should be the empty string.
  EXPECT_EQ(profile->string_table(0), "");

  // There should be no duplicates.
  absl::flat_hash_set<std::string> strings;
  strings.reserve(profile->string_table_size());
  strings.insert(profile->string_table().begin(),
                 profile->string_table().end());
  EXPECT_EQ(strings.size(), profile->string_table_size());
}

// A helper type alias for a list of samples and their labels.
using SampleLabels = std::vector<
    std::vector<std::pair<std::string, std::variant<int, std::string>>>>;

void CheckAndExtractSampleLabels(const perftools::profiles::Profile& converted,
                                 SampleLabels& extracted) { __builtin_trap() /* STUB: not implemented */; }

perftools::profiles::Profile MakeTestProfile(
    std::optional<absl::Time> start_time, const absl::Duration duration,
    const ProfileType profile_type) { __builtin_trap() /* STUB: not implemented */; }

TEST(ProfileConverterTest, NonHeapProfileDoesntHaveResidency) {
  const absl::Time start_time = absl::Now();
  constexpr absl::Duration kDuration = absl::Milliseconds(1500);
  const auto& converted =
      MakeTestProfile(start_time, kDuration, ProfileType::kPeakHeap);

  // Two sample types: [objects, count] and [space, bytes]
  std::vector<std::pair<std::string, std::string>> extracted_sample_type;
  absl::flat_hash_set<int> sample_types;
  for (const auto& s : converted.sample_type()) {
    auto& labels = extracted_sample_type.emplace_back();
    labels.first = converted.string_table(s.type());
    labels.second = converted.string_table(s.unit());

    ASSERT_TRUE(sample_types.insert(s.type()).second)
        << "Duplicate sample type #" << s.type() << ": "
        << converted.string_table(s.type());
  }
  // Require that the default_sample_type appeared in sample_type.
  EXPECT_THAT(sample_types, testing::Contains(converted.default_sample_type()));
  EXPECT_THAT(
      extracted_sample_type,
      UnorderedElementsAre(Pair("objects", "count"), Pair("space", "bytes")));
  EXPECT_EQ(converted.time_nanos(), absl::ToUnixNanos(start_time));

  absl::flat_hash_map<std::string, std::string> label_to_units;
  for (const auto& s : converted.sample()) {
    for (const auto& l : s.label()) {
      if (l.num_unit() != 0) {
        const std::string unit = converted.string_table(l.num_unit());
        auto it = label_to_units.insert({converted.string_table(l.key()), unit})
                      .first;
        // We expect units to be consistent for the same key, across samples.
        EXPECT_EQ(it->second, unit);
      }
    }
  }

  EXPECT_THAT(
      label_to_units,
      Each(Key(Not(AnyOf("sampled_resident_bytes",
                         "swapped_bytes")))));
}

TEST(ProfileConverterTest, HeapProfile) {
  constexpr absl::Duration kDuration = absl::Milliseconds(1500);
  const auto& converted =
      MakeTestProfile(std::nullopt, kDuration, ProfileType::kHeap);

  // Two sample types: [objects, count] and [space, bytes]
  std::vector<std::pair<std::string, std::string>> extracted_sample_type;
  absl::flat_hash_set<int> sample_types;
  for (const auto& s : converted.sample_type()) {
    auto& labels = extracted_sample_type.emplace_back();
    labels.first = converted.string_table(s.type());
    labels.second = converted.string_table(s.unit());

    ASSERT_TRUE(sample_types.insert(s.type()).second)
        << "Duplicate sample type #" << s.type() << ": "
        << converted.string_table(s.type());
  }
  // Require that the default_sample_type appeared in sample_type.
  EXPECT_THAT(sample_types, testing::Contains(converted.default_sample_type()));

  constexpr int kNumSamples = 6;
  // This is slightly redundant with the next line, but we need to loop over
  // each of the samples later.
  EXPECT_THAT(extracted_sample_type, SizeIs(kNumSamples));
  EXPECT_THAT(
      extracted_sample_type,
      UnorderedElementsAre(
          Pair("objects", "count"), Pair("space", "bytes"),
          Pair("resident_space", "bytes"), Pair("stale_space", "bytes"),
          Pair("locked_space", "bytes"), Pair("swapped_space", "bytes")));

  SampleLabels extracted_labels;
  {
    SCOPED_TRACE("Profile");
    ASSERT_NO_FATAL_FAILURE(
        CheckAndExtractSampleLabels(converted, extracted_labels));
  }

  absl::flat_hash_map<std::string, std::string> label_to_units;
  std::vector<absl::flat_hash_map<std::string, int>> extracted_samples;
  for (const auto& s : converted.sample()) {
    extracted_samples.emplace_back();
    for (const auto& l : s.label()) {
      if (l.num_unit() != 0) {
        const std::string unit = converted.string_table(l.num_unit());
        auto it = label_to_units.insert({converted.string_table(l.key()), unit})
                      .first;
        // We expect units to be consistent for the same key, across samples.
        EXPECT_EQ(it->second, unit);
      }
    }
    ASSERT_EQ(s.value_size(), converted.sample_type_size());
    for (int i = 0; i < s.value_size(); ++i) {
      extracted_samples.back().emplace(
          converted.string_table(converted.sample_type(i).type()), s.value(i));
    }
  }

  EXPECT_THAT(label_to_units, IsSupersetOf({
                                  Pair("bytes", "bytes"),
                                  Pair("request", "bytes"),
                                  Pair("alignment", "bytes"),
                                  Pair("access_hint", "access_hint"),
                                  Pair("token_id", "token_id"),
                              }));

  EXPECT_THAT(
      label_to_units,
      Each(Key(Not(AnyOf("sampled_resident_bytes",
                         "swapped_bytes")))));

  EXPECT_THAT(
      extracted_labels,
      UnorderedElementsAre(
          UnorderedElementsAre(
              Pair("bytes", 16), Pair("request", 2), Pair("alignment", 4),
              Pair("stale_scan_period", 10),
              Pair("access_hint", 254), Pair("access_allocated", "cold"),
              Pair("token_id", 0), Pair("size_returning", 1),
              Pair("guarded_status", "RateLimited"),
              Pair("allocation type", "new")),
          UnorderedElementsAre(
              Pair("bytes", 8), Pair("request", 4),
              Pair("stale_scan_period", 10),
              Pair("access_hint", 1), Pair("access_allocated", "hot"),
              Pair("token_id", 0), Pair("guarded_status", "NoAvailableSlots"),
              Pair("allocation type", "malloc")),
          UnorderedElementsAre(Pair("bytes", 16), Pair("request", 16),
                               Pair("stale_scan_period", 10),
                               Pair("access_hint", 0),
                               Pair("access_allocated", "hot"),
                               Pair("token_id", 0), Pair("size_returning", 1),
                               Pair("guarded_status", "RateLimited"),
                               Pair("allocation type", "aligned malloc")),
          UnorderedElementsAre(
              Pair("bytes", 16), Pair("request", 2), Pair("alignment", 4),
              Pair("stale_scan_period", 10),
              Pair("access_hint", 253), Pair("access_allocated", "cold"),
              Pair("token_id", 1), Pair("size_returning", 1),
              Pair("guarded_status", "RateLimited"),
              Pair("allocation type", "new")),
          UnorderedElementsAre(
              Pair("bytes", 16), Pair("request", 2), Pair("alignment", 4),
              Pair("stale_scan_period", 10),
              Pair("access_hint", 253), Pair("access_allocated", "cold"),
              Pair("token_id", 1), Pair("size_returning", 1),
              Pair("guarded_status", "Filtered"),
              Pair("allocation type", "new")),
          UnorderedElementsAre(
              Pair("bytes", 16), Pair("request", 2), Pair("alignment", 4),
              Pair("stale_scan_period", 10),
              Pair("access_hint", 253), Pair("access_allocated", "cold"),
              Pair("token_id", 1), Pair("size_returning", 1),
              Pair("guarded_status", "Guarded"),
              Pair("allocation type", "new"))));

  EXPECT_THAT(extracted_samples,
              UnorderedElementsAre(IsSupersetOf({
                                       Pair("resident_space", 64),
                                       Pair("swapped_space", 0),
                                       Pair("space", 3702),
                                       Pair("objects", 6),
                                   }),
                                   IsSupersetOf({
                                       Pair("resident_space", 40),
                                       Pair("swapped_space", 0),
                                       Pair("space", 4690),
                                       Pair("objects", 10),
                                   }),
                                   IsSupersetOf({
                                       Pair("resident_space", 0),
                                       Pair("swapped_space", 0),
                                       Pair("space", 2345),
                                       Pair("objects", 8),
                                   }),
                                   IsSupersetOf({
                                       Pair("resident_space", 32),
                                       Pair("swapped_space", 0),
                                       Pair("space", 1235),
                                       Pair("objects", 2),
                                   }),
                                   IsSupersetOf({
                                       Pair("resident_space", 32),
                                       Pair("swapped_space", 0),
                                       Pair("space", 1235),
                                       Pair("objects", 2),
                                   }),
                                   IsSupersetOf({
                                       Pair("resident_space", 32),
                                       Pair("swapped_space", 0),
                                       Pair("space", 1235),
                                       Pair("objects", 2),
                                   })));

  ASSERT_EQ(converted.sample().size(), kNumSamples);
  // The addresses for the samples at stack[0], stack[1] should match.
  for (int i = 0; i < kNumSamples; ++i) {
    ASSERT_GE(converted.sample(i).location_id().size(), 2) << i;
    if (i > 0) {
      EXPECT_EQ(converted.sample(i - 1).location_id(0),
                converted.sample(i).location_id(0))
          << i;
      EXPECT_EQ(converted.sample(i - 1).location_id(1),
                converted.sample(i).location_id(1))
          << i;
    }
  }

  EXPECT_TRUE(RE2::FullMatch("TCMallocInternalNew",
                             converted.string_table(converted.drop_frames())));
  // No keep frames.
  EXPECT_EQ(converted.string_table(converted.keep_frames()), "");

  EXPECT_EQ(converted.duration_nanos(), absl::ToInt64Nanoseconds(kDuration));
  EXPECT_EQ(converted.time_nanos(), 0);

  // Period type [space, bytes]
  EXPECT_EQ(converted.string_table(converted.period_type().type()), "space");
  EXPECT_EQ(converted.string_table(converted.period_type().unit()), "bytes");

  // Period not set
  EXPECT_EQ(converted.period(), 0);
}

// This test is to check that profile of type other than `kHeap` should not have
// residency info available, even if samples' `span_start_address` is not null.
TEST(ProfileBuilderTest, PeakHeapProfile) {
  const absl::Time start_time = absl::Now();
  constexpr absl::Duration kDuration = absl::Milliseconds(1500);
  auto fake_profile = std::make_unique<FakeProfile>();
  fake_profile->SetType(ProfileType::kPeakHeap);
  fake_profile->SetDuration(kDuration);
  fake_profile->SetStartTime(start_time);

  std::vector<Profile::Sample> samples;

  {
    auto& sample = samples.emplace_back();
    sample.sum = 1234;
    sample.count = 2;
    sample.requested_size = 2;
    sample.requested_alignment = std::align_val_t{4};
    sample.requested_size_returning = true;
    sample.allocated_size = 16;

    std::vector<char> bytes(sample.allocated_size);
    sample.span_start_address = bytes.data();

    sample.depth = 3;
    sample.stack[0] = absl::bit_cast<void*>(uintptr_t{0x12345});
    sample.stack[1] = absl::bit_cast<void*>(uintptr_t{0x45123});
    sample.stack[2] = reinterpret_cast<void*>(&ProfileAccessor::MakeProfile);
    sample.access_hint = hot_cold_t{254};
    sample.access_allocated = Profile::Sample::Access::Cold;
    sample.token_id = TokenId{0};
  }

  {
    auto& sample = samples.emplace_back();
    sample.sum = 2345;
    sample.count = 5;
    sample.requested_size = 4;
    sample.requested_alignment = std::nullopt;
    sample.requested_size_returning = false;
    sample.allocated_size = 8;

    std::vector<char> bytes(sample.allocated_size);
    sample.span_start_address = bytes.data();

    sample.depth = 2;
    sample.stack[0] = absl::bit_cast<void*>(uintptr_t{0x12345});
    sample.stack[1] = reinterpret_cast<void*>(&RealPath);
    sample.access_hint = hot_cold_t{1};
    sample.access_allocated = Profile::Sample::Access::Hot;
    sample.token_id = TokenId{0};
  }

  fake_profile->SetSamples(std::move(samples));
  Profile profile = ProfileAccessor::MakeProfile(std::move(fake_profile));
  auto converted_or = MakeProfileProto(profile);
  ASSERT_TRUE(converted_or.ok());
  const auto& converted = **converted_or;

  SampleLabels extracted;
  {
    SCOPED_TRACE("Profile");
    ASSERT_NO_FATAL_FAILURE(CheckAndExtractSampleLabels(converted, extracted));
  }

  EXPECT_THAT(
      extracted,
      UnorderedElementsAre(
          UnorderedElementsAre(
              Pair("bytes", 16), Pair("request", 2), Pair("alignment", 4),
              Pair("access_hint", 254), Pair("access_allocated", "cold"),
              Pair("token_id", 0), Pair("size_returning", 1),
              Pair("guarded_status", "NotAttempted"),
              Pair("allocation type", "new")),
          UnorderedElementsAre(
              Pair("bytes", 8), Pair("request", 4),
              Pair("access_hint", 1), Pair("access_allocated", "hot"),
              Pair("token_id", 0), Pair("guarded_status", "NotAttempted"),
              Pair("allocation type", "new"))));

  ASSERT_GE(converted.sample().size(), 2);
  ASSERT_GE(converted.sample(0).location_id().size(), 2);
  ASSERT_GE(converted.sample(1).location_id().size(), 2);
  EXPECT_EQ(converted.sample(0).location_id(0),
            converted.sample(1).location_id(0));

  EXPECT_EQ(converted.time_nanos(), absl::ToUnixNanos(start_time));
}

perftools::profiles::Profile MakeTestLifetimeProfile(absl::Time start_time,
                                                     absl::Duration duration) { __builtin_trap() /* STUB: not implemented */; }

TEST(ProfileBuilderTest, LifetimeProfile) {
  const absl::Time start_time = absl::Now();
  constexpr absl::Duration kDuration = absl::Milliseconds(1500);
  const auto converted = MakeTestLifetimeProfile(start_time, kDuration);
  const auto& string_table = converted.string_table();

  // Checks for lifetime (deallocation) profile specific fields.
  ASSERT_EQ(converted.sample_type_size(), 6);
  EXPECT_EQ(string_table.at(converted.sample_type(0).type()),
            "allocated_objects");
  EXPECT_EQ(string_table.at(converted.sample_type(1).type()),
            "allocated_space");
  EXPECT_EQ(string_table.at(converted.sample_type(2).type()),
            "deallocated_objects");
  EXPECT_EQ(string_table.at(converted.sample_type(3).type()),
            "deallocated_space");
  EXPECT_EQ(string_table.at(converted.sample_type(4).type()),
            "censored_allocated_objects");
  EXPECT_EQ(string_table.at(converted.sample_type(5).type()),
            "censored_allocated_space");

  ASSERT_EQ(converted.sample_size(), 3);
  // For the alloc sample, the values are in indices 0, 1.
  EXPECT_EQ(converted.sample(0).value(0), 2);
  EXPECT_EQ(converted.sample(0).value(1), 123);
  EXPECT_EQ(converted.sample(0).value(2), 0);
  EXPECT_EQ(converted.sample(0).value(3), 0);
  EXPECT_EQ(converted.sample(0).value(4), 0);
  EXPECT_EQ(converted.sample(0).value(5), 0);
  // For the dealloc sample, the values are in indices 2, 3.
  EXPECT_EQ(converted.sample(1).value(0), 0);
  EXPECT_EQ(converted.sample(1).value(1), 0);
  EXPECT_EQ(converted.sample(1).value(2), 2);
  EXPECT_EQ(converted.sample(1).value(3), 123);
  EXPECT_EQ(converted.sample(1).value(4), 0);
  EXPECT_EQ(converted.sample(1).value(5), 0);
  // For the censored alloc sample, the values are in indices 4, 5.
  EXPECT_EQ(converted.sample(2).value(0), 0);
  EXPECT_EQ(converted.sample(2).value(1), 0);
  EXPECT_EQ(converted.sample(2).value(2), 0);
  EXPECT_EQ(converted.sample(2).value(3), 0);
  EXPECT_EQ(converted.sample(2).value(4), 2);
  EXPECT_EQ(converted.sample(2).value(5), 123);

  // Check the location and mapping fields and extract sample, label pairs.
  SampleLabels extracted;
  {
    SCOPED_TRACE("LifetimeProfile");
    ASSERT_NO_FATAL_FAILURE(CheckAndExtractSampleLabels(converted, extracted));
  }

  // TODO(b/248332543): Reduce implementation duplication so that properties
  // (allocation type) of the original allocation are captured without this
  // duplication.
  EXPECT_THAT(
      extracted,
      UnorderedElementsAre(
          UnorderedElementsAre(
              Pair("bytes", 16), Pair("request", 2), Pair("alignment", 4),
              Pair("callstack-pair-id", 33), Pair("avg_lifetime", 77),
              Pair("stddev_lifetime", 22), Pair("min_lifetime", 55),
              Pair("max_lifetime", 99), Pair("active CPU", "same"),
              Pair("active vCPU", "same"), Pair("active L3", "same"),
              Pair("active NUMA", "same"), Pair("active thread", "different"),
              Pair("size_returning", 1), Pair("allocation type", "new"),
              Pair("guarded_status", "NotAttempted"), Pair("token_id", 0),
              Pair("access_hint", 0), Pair("access_allocated", "hot")),
          UnorderedElementsAre(
              Pair("bytes", 16), Pair("request", 2), Pair("alignment", 4),
              Pair("callstack-pair-id", 33), Pair("avg_lifetime", 77),
              Pair("stddev_lifetime", 22), Pair("min_lifetime", 55),
              Pair("max_lifetime", 99), Pair("active CPU", "same"),
              Pair("active vCPU", "same"), Pair("active L3", "same"),
              Pair("active NUMA", "same"), Pair("active thread", "different"),
              Pair("size_returning", 1), Pair("allocation type", "new"),
              Pair("guarded_status", "NotAttempted"), Pair("token_id", 0),
              Pair("access_hint", 0), Pair("access_allocated", "hot")),
          // Check the contents of the censored sample.
          UnorderedElementsAre(
              Pair("bytes", 16), Pair("request", 2), Pair("alignment", 4),
              Pair("callstack-pair-id", 34), Pair("avg_lifetime", 77),
              Pair("stddev_lifetime", 22), Pair("min_lifetime", 55),
              Pair("max_lifetime", 99), Pair("active CPU", "none"),
              Pair("active vCPU", "none"), Pair("active L3", "none"),
              Pair("active NUMA", "none"), Pair("active thread", "none"),
              Pair("size_returning", 1), Pair("allocation type", "new"),
              Pair("guarded_status", "NotAttempted"), Pair("token_id", 0),
              Pair("access_hint", 0), Pair("access_allocated", "hot"))));

  // Checks for common fields.
  EXPECT_TRUE(RE2::FullMatch("TCMallocInternalNew",
                             converted.string_table(converted.drop_frames())));
  // No keep frames.
  EXPECT_EQ(converted.string_table(converted.keep_frames()), "");

  EXPECT_EQ(converted.duration_nanos(), absl::ToInt64Nanoseconds(kDuration));
  EXPECT_EQ(converted.time_nanos(), absl::ToUnixNanos(start_time));

  // Period type [space, bytes]
  EXPECT_EQ(converted.string_table(converted.period_type().type()), "space");
  EXPECT_EQ(converted.string_table(converted.period_type().unit()), "bytes");

  // Period not set
  EXPECT_EQ(converted.period(), 0);
}

TEST(ProfileBuilderTest, SameTags) {
  const absl::Time start_time = absl::Now();
  constexpr absl::Duration kDuration = absl::Milliseconds(1500);

  const auto heap =
      MakeTestProfile(start_time, absl::ZeroDuration(), ProfileType::kHeap);
  const auto peakheap =
      MakeTestProfile(start_time, absl::ZeroDuration(), ProfileType::kPeakHeap);
  const auto fragmentation = MakeTestProfile(start_time, absl::ZeroDuration(),
                                             ProfileType::kFragmentation);
  const auto allocation =
      MakeTestProfile(start_time, kDuration, ProfileType::kAllocations);
  const auto lifetime = MakeTestLifetimeProfile(start_time, kDuration);

  auto ExtractTags = [&](const perftools::profiles::Profile& proto) {
    absl::flat_hash_set<std::string> tags;
    for (const auto& s : proto.sample()) {
      for (const auto& l : s.label()) {
        tags.insert(proto.string_table(l.key()));
      }
    }

    return tags;
  };

  auto heap_tags = ExtractTags(heap);
  auto peakheap_tags = ExtractTags(peakheap);
  auto fragmentation_tags = ExtractTags(fragmentation);
  auto allocation_tags = ExtractTags(allocation);
  EXPECT_THAT(heap_tags, testing::Contains("stale_scan_period"));
  heap_tags.erase("stale_scan_period");

  EXPECT_THAT(heap_tags, testing::ContainerEq(allocation_tags));
  EXPECT_THAT(heap_tags, testing::ContainerEq(peakheap_tags));
  EXPECT_THAT(heap_tags, testing::ContainerEq(fragmentation_tags));

  const absl::flat_hash_set<absl::string_view> lifetime_only_tags = {
      "callstack-pair-id", "stddev_lifetime", "active thread", "min_lifetime",
      "active NUMA",       "active CPU",      "active L3",     "active vCPU",
      "max_lifetime",      "avg_lifetime",
  };

  auto lifetime_tags = ExtractTags(lifetime);
  EXPECT_THAT(lifetime_tags, testing::IsSupersetOf(lifetime_only_tags));
  for (const auto tag : lifetime_only_tags) {
    lifetime_tags.erase(tag);
  }

  EXPECT_THAT(allocation_tags, testing::ContainerEq(lifetime_tags));
}

TEST(BuildId, CorruptImage_b180635896) {
  std::string image_path;
  const char* srcdir = thread_safe_getenv("TEST_SRCDIR");
  if (srcdir) {
    absl::StrAppend(&image_path, srcdir, "/");
  }
  const char* workspace = thread_safe_getenv("TEST_WORKSPACE");
  if (workspace) {
    absl::StrAppend(&image_path, workspace, "/");
  }
  absl::StrAppend(&image_path,
                  "tcmalloc/internal/testdata/b180635896.so");

  int fd = open(image_path.c_str(), O_RDONLY);
  ASSERT_TRUE(fd != -1) << "open: " << errno << " " << image_path;
  void* p = mmap(nullptr, /*size*/ 4096, PROT_READ, MAP_PRIVATE, fd, /*off*/ 0);
  ASSERT_TRUE(p != MAP_FAILED) << "mmap: " << errno;
  close(fd);

  const ElfW(Ehdr)* const ehdr = reinterpret_cast<ElfW(Ehdr)*>(p);
  dl_phdr_info info = {};
  info.dlpi_name = image_path.c_str();
  info.dlpi_addr = reinterpret_cast<ElfW(Addr)>(p);
  info.dlpi_phdr =
      reinterpret_cast<ElfW(Phdr)*>(info.dlpi_addr + ehdr->e_phoff);
  info.dlpi_phnum = ehdr->e_phnum;

  EXPECT_EQ(GetBuildId(&info), "");
  munmap(p, 4096);
}

// There are two PT_NOTE segments, one with .note.gnu.property and the other
// with .note.gnu.build-id. Test that we correctly skip .note.gnu.property.
//
// .note.gnu.property intentionally contains two NT_GNU_PROPERTY_TYPE_0 notes
// to simulate outputs from old linkers (no NT_GNU_PROPERTY_TYPE_0 merging).
// Test that we correctly parse and skip the notes.
TEST(BuildId, GnuProperty) {
  std::string image_path;
  const char* srcdir = thread_safe_getenv("TEST_SRCDIR");
  if (srcdir) {
    absl::StrAppend(&image_path, srcdir, "/");
  }
  const char* workspace = thread_safe_getenv("TEST_WORKSPACE");
  if (workspace) {
    absl::StrAppend(&image_path, workspace, "/");
  }
  absl::StrAppend(&image_path,
                  "tcmalloc/internal/testdata/gnu-property.so");

  int fd = open(image_path.c_str(), O_RDONLY);
  ASSERT_TRUE(fd != -1) << "open: " << errno << " " << image_path;
  void* p = mmap(nullptr, /*size*/ 4096, PROT_READ, MAP_PRIVATE, fd, /*off*/ 0);
  ASSERT_TRUE(p != MAP_FAILED) << "mmap: " << errno;
  close(fd);

  const ElfW(Ehdr)* const ehdr = reinterpret_cast<ElfW(Ehdr)*>(p);
  dl_phdr_info info = {};
  info.dlpi_name = image_path.c_str();
  info.dlpi_addr = reinterpret_cast<ElfW(Addr)>(p);
  info.dlpi_phdr =
      reinterpret_cast<ElfW(Phdr)*>(info.dlpi_addr + ehdr->e_phoff);
  info.dlpi_phnum = ehdr->e_phnum;

  EXPECT_EQ(GetBuildId(&info), "1f2a67344247b1cb91260e53c03817f9");
  munmap(p, 4096);
}

}  // namespace
}  // namespace tcmalloc_internal
}  // namespace tcmalloc
