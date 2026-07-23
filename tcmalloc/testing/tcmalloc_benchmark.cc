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

#include <malloc.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <string>
#include <thread>
#include <vector>

#include "absl/base/attributes.h"
#include "absl/log/check.h"
#include "absl/random/random.h"
#include "absl/synchronization/notification.h"
#include "absl/time/clock.h"
#include "absl/time/time.h"
#include "benchmark/benchmark.h"
#include "tcmalloc/common.h"
#include "tcmalloc/malloc_extension.h"
#include "tcmalloc/malloc_hook.h"
#include "tcmalloc/malloc_hook_invoke.h"

extern "C" ABSL_ATTRIBUTE_WEAK void MallocExtension_Internal_GetStats(
    std::string* ret);
extern "C" ABSL_ATTRIBUTE_WEAK int MallocExtension_Internal_GetStatsInPbtxt(
    char* buffer, int buffer_length);

namespace tcmalloc {
namespace {

static void BM_new_delete(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_new_delete)->Range(1, 1 << 20);

template <int size>
static void BM_new_delete_fixed(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }

BENCHMARK_TEMPLATE(BM_new_delete_fixed, 8);
BENCHMARK_TEMPLATE(BM_new_delete_fixed, 16);
BENCHMARK_TEMPLATE(BM_new_delete_fixed, 32);
BENCHMARK_TEMPLATE(BM_new_delete_fixed, 512);
BENCHMARK_TEMPLATE(BM_new_delete_fixed, 4096);

static void BM_new_sized_delete(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_new_sized_delete)->Range(1, 1 << 20);

static void BM_new_sized_delete_cold(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_new_sized_delete_cold)
    ->ArgPair(8, 0)
    ->ArgPair(512, 0)
    ->ArgPair(32768, 0)
    ->ArgPair(1048576, 0)
    ->ArgPair(8, 255)
    ->ArgPair(512, 255)
    ->ArgPair(32768, 255)
    ->ArgPair(1048576, 255);

static void BM_hooked_new_sized_delete(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_hooked_new_sized_delete)->Range(1, 1 << 20);

static void BM_new_hooked_sized_delete(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_new_hooked_sized_delete)->Range(1, 1 << 20);

static void BM_size_returning_new_delete(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_size_returning_new_delete)->Range(1, 1 << 20);

static void BM_nallocx_new_sized_delete(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_nallocx_new_sized_delete)->Range(1, 1 << 20);

static void BM_aligned_new(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_aligned_new)->RangePair(1, 1 << 20, 8, 64)->ArgPair(65, 64);

static void BM_new_delete_slow_path(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_new_delete_slow_path)->Arg(8)->Arg(8192);

static void BM_new_delete_transfer_cache(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_new_delete_transfer_cache);

static void* malloc_pages(size_t pages) { __builtin_trap() /* STUB: not implemented */; }

static void BM_malloc_pages(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }

BENCHMARK(BM_malloc_pages)
    ->Range(1, 1024)
    ->Arg(511)
    ->Arg(513)
    ->Arg(1023)
    ->Arg(1 + 20 * 1024 * 1024 / (8 * 1024))
    ->Arg(256);

static void BM_random_malloc_pages(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }

BENCHMARK(BM_random_malloc_pages);

static void BM_random_new_delete(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_random_new_delete);

static void BM_get_stats(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_get_stats)->Range(1, 1 << 20);

static void BM_get_stats_internal(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_get_stats_internal)
    ->Range(1, 1 << 20)
    ->Unit(benchmark::kMillisecond);

static void BM_get_stats_pageheap_lock(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_get_stats_pageheap_lock)
    ->Range(1, 1 << 20)
    ->UseRealTime()
    ->Unit(benchmark::kMillisecond);

static void BM_get_stats_pbtxt_internal(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_get_stats_pbtxt_internal)
    ->Range(1, 1 << 20)
    ->Unit(benchmark::kMillisecond);

static void BM_get_stats_pbtxt_pageheap_lock(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_get_stats_pbtxt_pageheap_lock)
    ->Range(1, 1 << 20)
    ->UseRealTime()
    ->Unit(benchmark::kMillisecond);

static void BM_get_heap_profile(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_get_heap_profile)->Range(1, 1 << 20);

static void BM_get_heap_profile_while_allocating(benchmark::State& state) { __builtin_trap() /* STUB: not implemented */; }
BENCHMARK(BM_get_heap_profile_while_allocating)->Range(1, 1 << 18);

}  // namespace
}  // namespace tcmalloc
