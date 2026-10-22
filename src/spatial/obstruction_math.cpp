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

#include "spatial/obstruction_math.h"

#include <cmath>

namespace amplitude_godot::spatial {

float combine_transmission(const std::vector<float> &p_amounts) {
	float passing = 1.0f;
	for (float amount : p_amounts) {
		passing *= 1.0f - saturate(amount);
	}
	return 1.0f - passing;
}

float distance_scale(float p_distance, float p_full, float p_max) {
	if (p_distance <= p_full) {
		return 1.0f;
	}
	if (p_max <= p_full) {
		return 0.0f;
	}
	return 1.0f - saturate((p_distance - p_full) / (p_max - p_full));
}

float smooth_to(float p_current, float p_target, float p_dt, float p_attack, float p_release) {
	const float tau = p_target > p_current ? p_attack : p_release;
	if (tau <= 0.0f) {
		return p_target;
	}
	return p_current + (p_target - p_current) * (1.0f - std::exp(-p_dt / tau));
}

Classification classify(float p_direct, bool p_any_indirect_open, bool p_multiple_rays) {
	if (p_direct <= kBlockedEpsilon) {
		return { 0.0f, 0.0f };
	}
	if (!p_multiple_rays || p_any_indirect_open) {
		return { p_direct, 0.0f };
	}
	return { 0.0f, p_direct };
}

std::vector<Vec2> make_disk_offsets(int p_count, uint32_t p_seed) {
	const int n = p_count > 1 ? p_count : 1;
	std::vector<Vec2> points;
	points.reserve(static_cast<size_t>(n));

	uint32_t state = p_seed != 0 ? p_seed : 0x9E3779B9u;
	auto next = [&state]() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return static_cast<float>(state & 0xFFFFFFu) / static_cast<float>(0x1000000u);
	};

	constexpr float k_two_pi = 6.28318530717958647692f;
	for (int i = 0; i < n; i++) {
		const float radius = std::sqrt(next());
		const float angle = next() * k_two_pi;
		points.push_back({ radius * std::cos(angle), radius * std::sin(angle) });
	}
	return points;
}

} // namespace amplitude_godot::spatial
