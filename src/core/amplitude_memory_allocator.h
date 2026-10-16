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

#pragma once

#include <SparkyStudios/Audio/Amplitude/Core/Memory.h>

namespace godot {
// SDK allocator backed by Godot's memalloc/memfree. Every block carries a 16-byte header
// {original pointer offset, size} directly before the returned address, so SizeOf works for
// any pointer and aligned blocks can be freed.
class GodotMemoryAllocator final : public SparkyStudios::Audio::Amplitude::MemoryAllocator {
public:
	using AmVoidPtr = SparkyStudios::Audio::Amplitude::AmVoidPtr;
	using AmSize = SparkyStudios::Audio::Amplitude::AmSize;
	using AmUInt32 = SparkyStudios::Audio::Amplitude::AmUInt32;
	using eMemoryPoolKind = SparkyStudios::Audio::Amplitude::eMemoryPoolKind;

	AmVoidPtr Malloc(eMemoryPoolKind pool, AmSize size) override;
	AmVoidPtr Realloc(eMemoryPoolKind pool, AmVoidPtr address, AmSize size) override;
	AmVoidPtr Malign(eMemoryPoolKind pool, AmSize size, AmUInt32 alignment) override;
	AmVoidPtr Realign(eMemoryPoolKind pool, AmVoidPtr address, AmSize size, AmUInt32 alignment) override;
	void Free(eMemoryPoolKind pool, AmVoidPtr address) override;
	AmSize SizeOf(eMemoryPoolKind pool, AmVoidPtr address) override;
};
} // namespace godot
