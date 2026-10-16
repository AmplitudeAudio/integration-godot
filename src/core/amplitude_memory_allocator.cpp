// Copyright (c) 2024-present Sparky Studios. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "amplitude_memory_allocator.h"

#include <godot_cpp/core/memory.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

using namespace SparkyStudios::Audio::Amplitude;

namespace godot {
namespace {
struct BlockHeader {
	uint64_t offset; // distance from the start of the raw allocation to the user address
	uint64_t size; // user-requested size
};
static_assert(sizeof(BlockHeader) == 16, "The block header must be 16 bytes");

constexpr size_t kMinAlignment = std::max<size_t>(16, alignof(std::max_align_t));

size_t normalize_alignment(AmUInt32 alignment) {
	size_t a = alignment < kMinAlignment ? kMinAlignment : static_cast<size_t>(alignment);
	if ((a & (a - 1)) != 0) { // not a power of two: round up
		size_t p = kMinAlignment;
		while (p < a) {
			p <<= 1;
		}
		a = p;
	}
	return a;
}

BlockHeader *header_of(void *p_address) {
	return reinterpret_cast<BlockHeader *>(static_cast<uint8_t *>(p_address) - sizeof(BlockHeader));
}

void *allocate(size_t p_size, size_t p_alignment) {
	const size_t total = p_size + p_alignment + sizeof(BlockHeader);
	if (total < p_size) { // overflow
		return nullptr;
	}
	uint8_t *raw = static_cast<uint8_t *>(memalloc(total));
	if (raw == nullptr) {
		return nullptr;
	}
	const uintptr_t first = reinterpret_cast<uintptr_t>(raw) + sizeof(BlockHeader);
	const uintptr_t aligned = (first + (p_alignment - 1)) & ~static_cast<uintptr_t>(p_alignment - 1);
	uint8_t *user = reinterpret_cast<uint8_t *>(aligned);
	BlockHeader *header = header_of(user);
	header->offset = static_cast<uint64_t>(user - raw);
	header->size = p_size;
	return user;
}
} // namespace

AmVoidPtr GodotMemoryAllocator::Malloc(eMemoryPoolKind, AmSize size) {
	return allocate(size, kMinAlignment);
}

AmVoidPtr GodotMemoryAllocator::Malign(eMemoryPoolKind, AmSize size, AmUInt32 alignment) {
	return allocate(size, normalize_alignment(alignment));
}

AmVoidPtr GodotMemoryAllocator::Realloc(eMemoryPoolKind pool, AmVoidPtr address, AmSize size) {
	return Realign(pool, address, size, static_cast<AmUInt32>(kMinAlignment));
}

AmVoidPtr GodotMemoryAllocator::Realign(eMemoryPoolKind pool, AmVoidPtr address, AmSize size, AmUInt32 alignment) {
	if (address == nullptr) {
		return Malign(pool, size, alignment);
	}
	void *fresh = Malign(pool, size, alignment);
	if (fresh == nullptr) {
		return nullptr; // the original block stays valid, as with realloc
	}
	const size_t old_size = static_cast<size_t>(header_of(address)->size);
	std::memcpy(fresh, address, old_size < size ? old_size : size);
	Free(pool, address);
	return fresh;
}

void GodotMemoryAllocator::Free(eMemoryPoolKind, AmVoidPtr address) {
	if (address == nullptr) {
		return;
	}
	uint8_t *raw = static_cast<uint8_t *>(address) - header_of(address)->offset;
	memfree(raw);
}

AmSize GodotMemoryAllocator::SizeOf(eMemoryPoolKind, AmVoidPtr address) {
	return address == nullptr ? 0 : static_cast<AmSize>(header_of(address)->size);
}
} // namespace godot
