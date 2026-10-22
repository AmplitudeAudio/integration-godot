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

#include "spatial/spatial_math.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace amplitude_godot::spatial {

// Something that lives in the spatial world: it reports where it is and receives its room and environment factors.
class SpatialTarget {
public:
	virtual ~SpatialTarget() = default;
	virtual Vec3 spatial_location() const = 0;
	// 0 = no room.
	virtual void apply_room(uint64_t p_room_id) = 0;
	virtual void apply_environment_factor(uint64_t p_env_id, float p_factor) = 0;
};

struct EnvironmentCandidate {
	uint64_t id = 0;
	ZoneShape zone;
	float blend = 0.0f;
};

// Assigns each target its room and environment factors, recomputing only when the target moved or the world changed.
class SpatialProcessor {
public:
	// Metres (Flax: 1 cm).
	static constexpr float kMoveThreshold = 0.01f;
	static constexpr float kFactorEpsilon = 0.001f;

	void add_target(SpatialTarget *p_target);
	// A removed target is never touched again, even when removed from inside an update callback.
	void remove_target(SpatialTarget *p_target);
	// Bumps the world version.
	void set_world(std::vector<RoomCandidate> p_rooms, std::vector<EnvironmentCandidate> p_envs);
	void update(bool p_apply_rooms, bool p_apply_envs);
	// The room is going away: its SDK object may come back as another state, so targets that have it applied are
	// re-applied on the next update even when the same id is picked again.
	void invalidate_room(uint64_t p_room_id);

	size_t last_updated_count() const { return m_last_updated_count; }
	size_t target_count() const;
	void clear();

private:
	struct TargetState {
		SpatialTarget *target = nullptr; // null once removed during an update.
		bool has_location = false;
		Vec3 last_location;
		bool room_dirty = true;
		bool env_dirty = true;
		uint64_t room_version = 0;
		uint64_t env_version = 0;
		uint64_t applied_room = 0;
		bool room_computed = false;
		std::unordered_map<uint64_t, float> applied_factors;
	};

	void update_rooms(TargetState &p_state, const Vec3 &p_location);
	void update_envs(TargetState &p_state, const Vec3 &p_location, const std::vector<EnvironmentCandidate> &p_envs);
	void compact();

	// Stable addresses so states survive additions made from inside callbacks.
	std::vector<std::unique_ptr<TargetState>> m_targets;
	std::vector<RoomCandidate> m_rooms;
	std::vector<EnvironmentCandidate> m_envs;
	uint64_t m_world_version = 1;
	size_t m_last_updated_count = 0;
	bool m_updating = false;
};

} // namespace amplitude_godot::spatial
