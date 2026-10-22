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

#include "spatial/spatial_world.h"

#include <algorithm>

namespace amplitude_godot::spatial {

void SpatialWorld::set_room(uint64_t p_id, const OrientedBox &p_box) {
	for (RoomCandidate &room : m_rooms) {
		if (room.id == p_id) {
			room.box = p_box;
			m_dirty = true;
			return;
		}
	}
	RoomCandidate room;
	room.id = p_id;
	room.box = p_box;
	m_rooms.push_back(room);
	m_dirty = true;
}

void SpatialWorld::remove_room(uint64_t p_id) {
	const auto it = std::remove_if(m_rooms.begin(), m_rooms.end(), [p_id](const RoomCandidate &p_r) { return p_r.id == p_id; });
	if (it != m_rooms.end()) {
		m_rooms.erase(it, m_rooms.end());
	}
	m_dirty = true;
}

void SpatialWorld::set_environment(uint64_t p_id, const ZoneShape &p_zone, float p_blend) {
	for (EnvironmentCandidate &env : m_envs) {
		if (env.id == p_id) {
			env.zone = p_zone;
			env.blend = p_blend;
			m_dirty = true;
			return;
		}
	}
	EnvironmentCandidate env;
	env.id = p_id;
	env.zone = p_zone;
	env.blend = p_blend;
	m_envs.push_back(env);
	m_dirty = true;
}

void SpatialWorld::remove_environment(uint64_t p_id) {
	const auto it = std::remove_if(m_envs.begin(), m_envs.end(), [p_id](const EnvironmentCandidate &p_e) { return p_e.id == p_id; });
	if (it != m_envs.end()) {
		m_envs.erase(it, m_envs.end());
	}
	m_dirty = true;
}

void SpatialWorld::rebuild(SpatialProcessor &p_processor) {
	p_processor.set_world(m_rooms, m_envs);
	m_dirty = false;
}

void SpatialWorld::clear() {
	m_rooms.clear();
	m_envs.clear();
	m_dirty = true;
}

} // namespace amplitude_godot::spatial
