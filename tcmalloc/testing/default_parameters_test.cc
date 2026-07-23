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

#include <cstdio>

#include "absl/strings/str_format.h"
#include "absl/time/time.h"
#include "tcmalloc/malloc_extension.h"

namespace tcmalloc {
namespace {

constexpr int64_t kDefaultProfileSamplingInterval = 2 << 20;
#ifdef NDEBUG
constexpr int64_t kDefaultGuardedSampleParameter = 50;
#else
constexpr int64_t kDefaultGuardedSampleParameter = 5;
#endif
constexpr int64_t kDefaultGuardedSamplingInterval =
    kDefaultGuardedSampleParameter * kDefaultProfileSamplingInterval;
constexpr absl::Duration kDefaultSkipSubreleaseShortInterval =
#if defined(TCMALLOC_INTERNAL_SMALL_BUT_SLOW)
    absl::ZeroDuration()
#else
    absl::Seconds(60)
#endif
    ;
constexpr MallocExtension::BytesPerSecond kDefaultBackgroundReleaseRate{
    0
};
constexpr absl::Duration kDefaultSkipSubreleaseLongInterval =
#if defined(TCMALLOC_INTERNAL_SMALL_BUT_SLOW)
    absl::ZeroDuration()
#else
    absl::Seconds(300)
#endif
    ;

bool TestProfileSamplingInterval() { __builtin_trap() /* STUB: not implemented */; }

bool TestGuardedSamplingInterval() { __builtin_trap() /* STUB: not implemented */; }

bool TestBackgroundReleaseRate() { __builtin_trap() /* STUB: not implemented */; }

bool TestSkipSubreleaseIntervals() { __builtin_trap() /* STUB: not implemented */; }

}  // namespace
}  // namespace tcmalloc

int main() { __builtin_trap() /* STUB: not implemented */; }
