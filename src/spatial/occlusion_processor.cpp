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

#include "spatial/occlusion_processor.h"

#include "spatial/obstruction_math.h"

#include <algorithm>
#include <cmath>

namespace amplitude_godot::spatial {

namespace {
constexpr float kMinAxisLength = 0.01f; // metres
constexpr float kWriteEpsilon = 0.001f;
} // namespace

void OcclusionProcessor::reset_indirect(SourceState &p_state) const {
	p_state.indirect_open.assign(m_offsets.size(), static_cast<int8_t>(-1));
	p_state.cursor = 0;
}

void OcclusionProcessor::add_source(OcclusionSource *p_source) {
	if (!p_source) {
		return;
	}
	for (const auto &state : m_states) {
		if (state->source == p_source) {
			return;
		}
	}
	auto state = std::make_unique<SourceState>();
	state->source = p_source;
	if (m_offsets_valid) {
		reset_indirect(*state);
	}
	m_states.push_back(std::move(state));
}

void OcclusionProcessor::remove_source(OcclusionSource *p_source) {
	if (!p_source) {
		return;
	}
	for (auto &state : m_states) {
		if (state->source == p_source) {
			state->source = nullptr;
		}
	}
	if (!m_updating) {
		compact();
	}
}

void OcclusionProcessor::replace_source(OcclusionSource *p_old, OcclusionSource *p_new) {
	if (!p_old || !p_new || p_old == p_new) {
		return;
	}
	for (const auto &state : m_states) {
		if (state->source == p_new) {
			// The new source is already registered: the old one just goes away.
			remove_source(p_old);
			return;
		}
	}
	for (auto &state : m_states) {
		if (state->source == p_old) {
			state->source = p_new;
		}
	}
}

void OcclusionProcessor::compact() {
	m_states.erase(std::remove_if(m_states.begin(), m_states.end(),
								  [](const std::unique_ptr<SourceState> &p_state) { return p_state->source == nullptr; }),
				   m_states.end());
}

size_t OcclusionProcessor::source_count() const {
	return static_cast<size_t>(std::count_if(m_states.begin(), m_states.end(),
											 [](const std::unique_ptr<SourceState> &p_state) { return p_state->source != nullptr; }));
}

void OcclusionProcessor::clear() {
	if (m_updating) {
		for (auto &state : m_states) {
			state->source = nullptr;
		}
	} else {
		m_states.clear();
	}
	m_last_rays = 0;
}

void OcclusionProcessor::ensure_offsets(const OcclusionSettings &p_settings) {
	const size_t wanted = static_cast<size_t>(std::max(p_settings.indirect_ray_count, 1));
	if (m_offsets_valid && m_offsets.size() == wanted && m_seed == p_settings.random_seed) {
		return;
	}
	m_offsets = make_disk_offsets(p_settings.indirect_ray_count, p_settings.random_seed);
	m_seed = p_settings.random_seed;
	m_offsets_valid = true;
	for (auto &state : m_states) {
		reset_indirect(*state);
	}
}

void OcclusionProcessor::serve(SourceState &p_state, const Vec3 &p_listener, const OcclusionSettings &p_settings, const CastFn &p_cast, int &p_budget) {
	OcclusionSource *source = p_state.source;
	const bool multiple = source->obstruction_mode() == ObstructionMode::MultipleRays;
	const int cost = multiple ? 2 : 1;
	p_budget -= cost;
	m_last_rays += cost;
	p_state.frames_since_cast = 0;

	const Vec3 from = source->occlusion_location();
	p_state.direct_amount = p_cast(*source, from, p_listener);
	if (!p_state.source) {
		return; // removed from inside the cast
	}
	if (p_state.direct_amount < 0.0f) {
		// Not castable: ineligible this tick, and the rays were never spent.
		p_budget += cost;
		m_last_rays -= cost;
		p_state.target_obstruction = p_state.target_occlusion = 0.0f;
		return;
	}
	if (m_observer) {
		m_observer({ source, from, p_listener, false, p_state.direct_amount });
		if (!p_state.source) {
			return;
		}
	}

	if (multiple) {
		// Disk perpendicular to the direct path, centred on the listener.
		Vec3 axis = p_listener - from;
		if (axis.length_squared() < kMinAxisLength * kMinAxisLength) {
			axis = Vec3(0.0f, 0.0f, -1.0f);
		}
		axis = axis.normalized();
		Vec3 right = axis.cross(Vec3(0.0f, 1.0f, 0.0f));
		if (right.length_squared() < 0.0001f) {
			right = axis.cross(Vec3(1.0f, 0.0f, 0.0f));
		}
		right = right.normalized();
		const Vec3 up = right.cross(axis);

		const size_t index = p_state.cursor % m_offsets.size();
		const Vec2 o = m_offsets[index];
		const Vec3 target = p_listener + (right * o.x + up * o.y) * p_settings.indirect_radius;
		const float indirect = p_cast(*source, from, target);
		if (!p_state.source) {
			return;
		}
		if (indirect < 0.0f) {
			p_state.target_obstruction = p_state.target_occlusion = 0.0f;
			return;
		}
		if (m_observer) {
			m_observer({ source, from, target, true, indirect });
			if (!p_state.source) {
				return;
			}
		}
		p_state.indirect_open[index] = indirect < kIndirectOpenThreshold ? 1 : 0;
		p_state.cursor++;
	}

	bool any_open = false;
	for (const int8_t v : p_state.indirect_open) {
		any_open = any_open || v == 1;
	}
	const Classification c = classify(p_state.direct_amount, any_open, multiple);
	p_state.target_obstruction = c.obstruction;
	p_state.target_occlusion = c.occlusion;
}

void OcclusionProcessor::update(const Vec3 *p_listener, float p_dt, const OcclusionSettings &p_settings, const CastFn &p_cast) {
	m_last_rays = 0;
	if (m_updating) {
		return;
	}
	m_updating = true;
	ensure_offsets(p_settings);

	// Sources added from a callback join the next update.
	const size_t count = m_states.size();

	// 1. Decide who is a candidate.
	std::vector<SourceState *> candidates;
	candidates.reserve(count);
	for (size_t i = 0; i < count; i++) {
		SourceState &state = *m_states[i];
		if (!state.source) {
			continue;
		}
		bool eligible = false;
		float distance = 0.0f;
		if (p_listener && p_cast) {
			const OcclusionSource &src = *state.source;
			distance = (src.occlusion_location() - *p_listener).length();
			eligible = src.obstruction_mode() != ObstructionMode::None && src.is_occlusion_active() && distance <= p_settings.max_distance;
		}
		if (!eligible) {
			state.target_obstruction = state.target_occlusion = 0.0f;
			state.frames_since_cast = 0;
			continue;
		}
		state.priority = static_cast<float>(state.frames_since_cast + 1) * (1.0f - distance / std::max(p_settings.max_distance, 0.01f));
		candidates.push_back(&state);
	}

	// 2. Highest priority first (stable on ties), then spend the budget.
	std::stable_sort(candidates.begin(), candidates.end(),
					 [](const SourceState *a, const SourceState *b) { return a->priority > b->priority; });
	int budget = p_settings.ray_budget_per_frame;
	for (SourceState *state : candidates) {
		if (!state->source) {
			continue;
		}
		const int cost = state->source->obstruction_mode() == ObstructionMode::MultipleRays ? 2 : 1;
		if (budget < cost) {
			state->frames_since_cast++;
			continue;
		}
		serve(*state, *p_listener, p_settings, p_cast, budget);
	}

	// 3. Smooth every source every frame and write the changes.
	for (size_t i = 0; i < count; i++) {
		SourceState &state = *m_states[i];
		if (!state.source) {
			continue;
		}
		state.obstruction = smooth_to(state.obstruction, state.target_obstruction, p_dt, p_settings.attack_time, p_settings.release_time);
		state.occlusion = smooth_to(state.occlusion, state.target_occlusion, p_dt, p_settings.attack_time, p_settings.release_time);

		if (std::fabs(state.obstruction - state.written_obstruction) > kWriteEpsilon || std::fabs(state.occlusion - state.written_occlusion) > kWriteEpsilon) {
			state.written_obstruction = state.obstruction;
			state.written_occlusion = state.occlusion;
			state.source->apply_occlusion(state.obstruction, state.occlusion);
		}
	}

	m_updating = false;
	compact();
}

} // namespace amplitude_godot::spatial
