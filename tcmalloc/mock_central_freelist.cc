// Copyright 2020 The TCMalloc Authors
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

#include "tcmalloc/mock_central_freelist.h"

#include "gtest/gtest.h"
#include "absl/base/internal/spinlock.h"
#include "absl/types/span.h"
#include "tcmalloc/internal/logging.h"

namespace tcmalloc {
namespace tcmalloc_internal {

void RealCentralFreeListForTesting::AllocateBatch(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

void RealCentralFreeListForTesting::FreeBatch(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

void MinimalFakeCentralFreeList::AllocateBatch(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

void MinimalFakeCentralFreeList::FreeBatch(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

void MinimalFakeCentralFreeList::InsertRange(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

int MinimalFakeCentralFreeList::RemoveRange(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

void FakeCentralFreeList::AllocateBatch(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

void FakeCentralFreeList::FreeBatch(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

void FakeCentralFreeList::InsertRange(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

int FakeCentralFreeList::RemoveRange(absl::Span<void*> batch) { __builtin_trap() /* STUB: not implemented */; }

}  // namespace tcmalloc_internal
}  // namespace tcmalloc
