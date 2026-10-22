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

#include "spatial/spatial_types.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace amplitude_godot::spatial {

enum class ObstructionMode : int {
	None = 0,
	SingleRay = 1,
	MultipleRays = 2,
};

// A thing that can be occluded. The processor never touches a source after remove_source() returns.
class OcclusionSource {
public:
	virtual ~OcclusionSource() = default;
	virtual Vec3 occlusion_location() const = 0;
	virtual ObstructionMode obstruction_mode() const = 0;
	virtual bool is_occlusion_active() const = 0;
	virtual void apply_occlusion(float p_obstruction, float p_occlusion) = 0;
};

struct OcclusionSettings {
	float max_distance = 50.0f;
	float full_obstruction_distance = 10.0f;
	int ray_budget_per_frame = 16;
	int indirect_ray_count = 8;
	float indirect_radius = 1.5f;
	uint32_t random_seed = 1337;
	float attack_time = 0.05f;
	float release_time = 0.25f;
};

struct RayCast {
	const OcclusionSource *source = nullptr;
	Vec3 from, to;
	bool indirect = false;
	float amount = 0.0f;
};

// Returns the combined amount (0..1) of everything between the two points, for this source.
// A negative value means "not castable" (world or dimension mismatch): the source is ineligible this tick.
using CastFn = std::function<float(OcclusionSource &p_source, const Vec3 &p_from, const Vec3 &p_to)>;
using RayObserver = std::function<void(const RayCast &)>;

class OcclusionProcessor {
public:
	void add_source(OcclusionSource *p_source);
	// Safe from inside apply_occlusion, the cast function and the observer.
	void remove_source(OcclusionSource *p_source);
	// Swaps the stored pointer of p_old for p_new in place, keeping the values and the state (so they keep smoothing
	// instead of snapping). Safe from inside the same callbacks as remove_source. Does nothing when p_old is unknown.
	void replace_source(OcclusionSource *p_old, OcclusionSource *p_new);

	// p_listener == nullptr: no rays, every source targets 0, smoothing and writes still run.
	void update(const Vec3 *p_listener, float p_dt, const OcclusionSettings &p_settings, const CastFn &p_cast);

	void set_observer(RayObserver p_observer) { m_observer = std::move(p_observer); }
	int last_ray_count() const { return m_last_rays; }
	size_t source_count() const;
	void clear();

private:
	struct SourceState {
		OcclusionSource *source = nullptr; // nullptr = removed (tombstone)
		float target_obstruction = 0.0f;
		float target_occlusion = 0.0f;
		float obstruction = 0.0f;
		float occlusion = 0.0f;
		float written_obstruction = 0.0f;
		float written_occlusion = 0.0f;
		float direct_amount = 0.0f;
		float priority = 0.0f;
		int frames_since_cast = 0;
		size_t cursor = 0;
		std::vector<int8_t> indirect_open; // -1 unknown, 0 blocked, 1 open
	};

	void reset_indirect(SourceState &p_state) const;
	void ensure_offsets(const OcclusionSettings &p_settings);
	void serve(SourceState &p_state, const Vec3 &p_listener, const OcclusionSettings &p_settings, const CastFn &p_cast, int &p_budget);
	void compact();

	std::vector<std::unique_ptr<SourceState>> m_states;
	std::vector<Vec2> m_offsets;
	uint32_t m_seed = 0;
	bool m_offsets_valid = false;
	int m_last_rays = 0;
	bool m_updating = false;
	RayObserver m_observer;
};

} // namespace amplitude_godot::spatial
