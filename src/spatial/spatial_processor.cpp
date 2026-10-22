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

#include "spatial/spatial_processor.h"

#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace amplitude_godot::spatial {

void SpatialProcessor::add_target(SpatialTarget *p_target) {
	if (!p_target) {
		return;
	}
	for (const auto &state : m_targets) {
		if (state->target == p_target) {
			return;
		}
	}
	auto state = std::make_unique<TargetState>();
	state->target = p_target;
	m_targets.push_back(std::move(state));
}

void SpatialProcessor::remove_target(SpatialTarget *p_target) {
	if (!p_target) {
		return;
	}
	for (auto &state : m_targets) {
		if (state->target == p_target) {
			state->target = nullptr;
		}
	}
	if (!m_updating) {
		compact();
	}
}

void SpatialProcessor::invalidate_room(uint64_t p_room_id) {
	for (auto &state : m_targets) {
		if (state->target && state->room_computed && state->applied_room == p_room_id) {
			state->room_computed = false;
			state->room_dirty = true;
		}
	}
}

void SpatialProcessor::compact() {
	m_targets.erase(std::remove_if(m_targets.begin(), m_targets.end(),
							[](const std::unique_ptr<TargetState> &p_state) { return p_state->target == nullptr; }),
			m_targets.end());
}

size_t SpatialProcessor::target_count() const {
	return static_cast<size_t>(std::count_if(m_targets.begin(), m_targets.end(),
			[](const std::unique_ptr<TargetState> &p_state) { return p_state->target != nullptr; }));
}

void SpatialProcessor::set_world(std::vector<RoomCandidate> p_rooms, std::vector<EnvironmentCandidate> p_envs) {
	m_rooms = std::move(p_rooms);
	m_envs = std::move(p_envs);
	m_world_version++;
}

void SpatialProcessor::clear() {
	if (m_updating) {
		for (auto &state : m_targets) {
			state->target = nullptr;
		}
	} else {
		m_targets.clear();
	}
	m_rooms.clear();
	m_envs.clear();
	m_world_version++;
	m_last_updated_count = 0;
}

void SpatialProcessor::update_rooms(TargetState &p_state, const Vec3 &p_location) {
	const uint64_t id = pick_room(m_rooms, p_location);
	if (!p_state.room_computed || id != p_state.applied_room) {
		p_state.applied_room = id;
		p_state.room_computed = true;
		p_state.target->apply_room(id);
	}
	p_state.room_dirty = false;
	p_state.room_version = m_world_version;
}

void SpatialProcessor::update_envs(TargetState &p_state, const Vec3 &p_location, const std::vector<EnvironmentCandidate> &envs) {
	std::unordered_set<uint64_t> present;
	present.reserve(envs.size());

	for (const EnvironmentCandidate &env : envs) {
		if (!p_state.target) {
			return;
		}
		present.insert(env.id);
		const float factor = environment_factor(env.zone, env.blend, p_location);
		const auto it = p_state.applied_factors.find(env.id);
		const float applied = it != p_state.applied_factors.end() ? it->second : 0.0f;
		if (std::fabs(factor - applied) > kFactorEpsilon) {
			p_state.applied_factors[env.id] = factor;
			p_state.target->apply_environment_factor(env.id, factor);
		}
	}

	std::vector<uint64_t> removed;
	for (const auto &entry : p_state.applied_factors) {
		if (present.find(entry.first) == present.end()) {
			removed.push_back(entry.first);
		}
	}
	for (const uint64_t id : removed) {
		p_state.applied_factors.erase(id);
		if (!p_state.target) {
			return;
		}
		p_state.target->apply_environment_factor(id, 0.0f);
	}

	p_state.env_dirty = false;
	p_state.env_version = m_world_version;
}

void SpatialProcessor::update(bool p_apply_rooms, bool p_apply_envs) {
	m_last_updated_count = 0;
	if (m_updating) {
		return;
	}
	m_updating = true;

	// One snapshot for the whole update: a callback may replace the world through the owner.
	std::vector<EnvironmentCandidate> envs;
	if (p_apply_envs) {
		envs = m_envs;
	}

	// Targets added from a callback join the next update.
	const size_t count = m_targets.size();
	for (size_t i = 0; i < count; i++) {
		TargetState &state = *m_targets[i];
		if (!state.target) {
			continue;
		}

		const Vec3 location = state.target->spatial_location();
		const float move_sq = (location - state.last_location).length_squared();
		if (!state.has_location || move_sq > kMoveThreshold * kMoveThreshold) {
			state.room_dirty = true;
			state.env_dirty = true;
		}

		bool updated = false;
		if (p_apply_rooms && (state.room_dirty || state.room_version != m_world_version)) {
			update_rooms(state, location);
			updated = true;
		}
		if (state.target && p_apply_envs && (state.env_dirty || state.env_version != m_world_version)) {
			update_envs(state, location, envs);
			updated = true;
		}

		// A disabled part keeps its dirty flag (it applies when enabled later) and must not stop the location from being
		// stored, or every target would be recomputed on every update.
		if ((!p_apply_rooms || !state.room_dirty) && (!p_apply_envs || !state.env_dirty)) {
			state.last_location = location;
			state.has_location = true;
		}
		if (updated) {
			m_last_updated_count++;
		}
	}

	m_updating = false;
	compact();
}

} // namespace amplitude_godot::spatial
