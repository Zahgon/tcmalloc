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
//
// A few routines that are useful for multiple tests in this directory.

#include "tcmalloc/testing/testutil.h"

#include <pthread.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>

#ifndef PR_SET_VMA
#define PR_SET_VMA 0x53564d41
#endif

#ifndef PR_SET_VMA_ANON_NAME
#define PR_SET_VMA_ANON_NAME 0
#endif

#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>

#include "tcmalloc/internal/logging.h"
#include "tcmalloc/internal/percpu.h"

// When compiled 64-bit and run on systems with swap several unittests will end
// up trying to consume all of RAM+swap, and that can take quite some time.  By
// limiting the address-space size we get sufficient coverage without blowing
// out job limits.
void SetTestResourceLimit(size_t limit) { __builtin_trap() /* STUB: not implemented */; }

// Fetch the current resource limit applied to the test job.
size_t GetTestResourceLimit() { __builtin_trap() /* STUB: not implemented */; }

namespace tcmalloc {
thread_local int ScopedFakeCpuId::test_vcpu_ =
    tcmalloc_internal::subtle::percpu::kCpuIdUninitialized;
namespace tcmalloc_internal::subtle::percpu {
int VirtualCpu::TestSynchronize() { __builtin_trap() /* STUB: not implemented */; }
}  // namespace tcmalloc_internal::subtle::percpu

std::string GetStatsInPbTxt() { __builtin_trap() /* STUB: not implemented */; }

// Short cut version of ADinf(z), z>0 (from Marsaglia)
// This returns the p-value for Anderson Darling statistic in
// the limit as n-> infinity. For finite n, apply the error fix below.
double AndersonDarlingInf(double z) { __builtin_trap() /* STUB: not implemented */; }

// Corrects the approximation error in AndersonDarlingInf for small values of n
// Add this to AndersonDarlingInf to get a better approximation
// (from Marsaglia)
double AndersonDarlingErrFix(int n, double x) { __builtin_trap() /* STUB: not implemented */; }

// Returns the AndersonDarling p-value given n and the value of the statistic
double AndersonDarlingPValue(int n, double z) { __builtin_trap() /* STUB: not implemented */; }

double AndersonDarlingStatistic(absl::Span<const double> random_sample) { __builtin_trap() /* STUB: not implemented */; }

// Tests if the array of doubles is uniformly distributed.
// Returns the p-value of the Anderson Darling Statistic
// for the given set of sorted random doubles
// See "Evaluating the Anderson-Darling Distribution" by
// Marsaglia and Marsaglia for details.
double AndersonDarlingTest(absl::Span<const double> random_sample) { __builtin_trap() /* STUB: not implemented */; }

bool NamedVMAsSupported() { __builtin_trap() /* STUB: not implemented */; }

}  // namespace tcmalloc
