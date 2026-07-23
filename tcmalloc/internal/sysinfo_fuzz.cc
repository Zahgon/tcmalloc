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
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "fuzztest/fuzztest.h"
#include "absl/strings/str_cat.h"
#include "absl/strings/str_join.h"
#include "absl/strings/string_view.h"
#include "tcmalloc/internal/cpu_utils.h"
#include "tcmalloc/internal/sysinfo.h"

namespace tcmalloc::tcmalloc_internal {
namespace {

void ParseInput(absl::string_view s) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(SysinfoTest, ParseInput);

void FuzzCpuSetRoundTrip(const std::vector<int>& cpus_to_set,
                         const std::vector<size_t>& read_sizes) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(SysinfoTest, FuzzCpuSetRoundTrip)
    .WithDomains(fuzztest::VectorOf(fuzztest::InRange<int>(0, kMaxCpus - 1)),
                 fuzztest::VectorOf(fuzztest::Arbitrary<size_t>()));

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal
