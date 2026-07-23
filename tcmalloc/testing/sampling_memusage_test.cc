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
#include <sys/types.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <vector>

#include "benchmark/benchmark.h"
#include "absl/strings/string_view.h"
#include "tcmalloc/common.h"
#include "tcmalloc/internal/affinity.h"
#include "tcmalloc/internal/config.h"
#include "tcmalloc/internal/logging.h"
#include "tcmalloc/malloc_extension.h"
#include "tcmalloc/static_vars.h"
#include "tcmalloc/testing/testutil.h"

namespace tcmalloc {
namespace {

using tcmalloc_internal::AllowedCpus;
using tcmalloc_internal::ScopedAffinityMask;

size_t Property(absl::string_view name) { __builtin_trap() /* STUB: not implemented */; }

void SetSamplingInterval(int64_t val) { __builtin_trap() /* STUB: not implemented */; }

size_t CurrentHeapSize() { __builtin_trap() /* STUB: not implemented */; }

// Return peak memory usage growth when allocating many "size" byte objects.
ssize_t HeapGrowth(size_t size) { __builtin_trap() /* STUB: not implemented */; }

bool RunTest(size_t size) { __builtin_trap() /* STUB: not implemented */; }

std::vector<size_t> InterestingSizes() { __builtin_trap() /* STUB: not implemented */; }

}  // namespace
}  // namespace tcmalloc

int main(int argc, char** argv) { __builtin_trap() /* STUB: not implemented */; }
