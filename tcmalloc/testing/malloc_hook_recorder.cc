// Copyright 2025 The TCMalloc Authors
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

#include "tcmalloc/testing/malloc_hook_recorder.h"

#include <cstddef>

#include "absl/base/optimization.h"

#define _GNU_SOURCE 1  // for mremap (in sys/mman.h)
#include <stdint.h>
#include <sys/mman.h>

#include <ostream>
#include <vector>

#include "absl/base/attributes.h"
#include "absl/base/macros.h"
#include "absl/debugging/stacktrace.h"
#include "tcmalloc/internal/logging.h"

ABSL_DEFINE_ATTRIBUTE_SECTION_VARS(google_malloc);
ABSL_DECLARE_ATTRIBUTE_SECTION_VARS(google_malloc);

#define ADDR_IN_ATTRIBUTE_SECTION(addr, name)                         \
  (reinterpret_cast<uintptr_t>(ABSL_ATTRIBUTE_SECTION_START(name)) <= \
       reinterpret_cast<uintptr_t>(addr) &&                           \
   reinterpret_cast<uintptr_t>(addr) <                                \
       reinterpret_cast<uintptr_t>(ABSL_ATTRIBUTE_SECTION_STOP(name)))

namespace tcmalloc {
namespace tcmalloc_testing {

static bool CheckSectionVars() { __builtin_trap() /* STUB: not implemented */; }

MallocHookRecorder::MallocHookRecorder(int log_size, bool overflow)
    : overflow_(overflow) { __builtin_trap() /* STUB: not implemented */; }

MallocHookRecorder::~MallocHookRecorder() { __builtin_trap() /* STUB: not implemented */; }

void MallocHookRecorder::Restart() { __builtin_trap() /* STUB: not implemented */; }

void MallocHookRecorder::Stop() { __builtin_trap() /* STUB: not implemented */; }

static bool IsMMap(MallocHookRecorder::Type t) { __builtin_trap() /* STUB: not implemented */; }

std::vector<MallocHookRecorder::CallEntry> MallocHookRecorder::ConsumeLog(
    bool include_mmap) { __builtin_trap() /* STUB: not implemented */; }

void MallocHookRecorder::AddLog(CallEntry entry) { __builtin_trap() /* STUB: not implemented */; }

void MallocHookRecorder::GlobalNewHook(const MallocHook::NewInfo& info) { __builtin_trap() /* STUB: not implemented */; }

void MallocHookRecorder::GlobalDeleteHook(const MallocHook::DeleteInfo& info) { __builtin_trap() /* STUB: not implemented */; }

thread_local MallocHookRecorder* MallocHookRecorder::tls_hook_ = nullptr;

bool operator==(const MallocHookRecorder::CallEntry& lhs,
                const MallocHookRecorder::CallEntry& rhs) { __builtin_trap() /* STUB: not implemented */; }

static const char* ToString(MallocHookRecorder::Caller caller) { __builtin_trap() /* STUB: not implemented */; }

static const char* ToString(HookMemoryMutable is_mutable) { __builtin_trap() /* STUB: not implemented */; }

std::ostream& operator<<(std::ostream& stream,
                         const MallocHookRecorder::CallEntry& lhs) { __builtin_trap() /* STUB: not implemented */; }

#undef ADDR_IN_ATTRIBUTE_SECTION

}  // namespace tcmalloc_testing
}  // namespace tcmalloc
