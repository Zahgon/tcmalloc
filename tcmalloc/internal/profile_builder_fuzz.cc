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

#include "tcmalloc/internal/profile_builder.h"

#if defined(__linux__)
#include <elf.h>
#include <link.h>
#endif  // defined(__linux__)

#include <cstddef>

#include "fuzztest/fuzztest.h"
#include "absl/strings/string_view.h"

namespace tcmalloc::tcmalloc_internal {
namespace {

void ParseBuildID(absl::string_view s) { __builtin_trap() /* STUB: not implemented */; }

FUZZ_TEST(ProfileBuilderTest, ParseBuildID)
    .WithDomains(fuzztest::String())
    ;

}  // namespace
}  // namespace tcmalloc::tcmalloc_internal
