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

#include "spatial/spatial_processor.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace amplitude_godot::spatial {

// Registry of rooms and environments. Registration order is preserved, which gives pick_room a stable tie-break.
class SpatialWorld {
public:
	// Registers or updates in place.
	void set_room(uint64_t p_id, const OrientedBox &p_box);
	void remove_room(uint64_t p_id);
	void set_environment(uint64_t p_id, const ZoneShape &p_zone, float p_blend);
	void remove_environment(uint64_t p_id);

	bool dirty() const { return m_dirty; }
	// set_world on the processor, then clears dirty.
	void rebuild(SpatialProcessor &p_processor);

	size_t room_count() const { return m_rooms.size(); }
	size_t environment_count() const { return m_envs.size(); }
	void clear();

private:
	std::vector<RoomCandidate> m_rooms;
	std::vector<EnvironmentCandidate> m_envs;
	bool m_dirty = false;
};

} // namespace amplitude_godot::spatial
