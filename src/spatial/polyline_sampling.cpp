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

#include "spatial/polyline_sampling.h"

namespace amplitude_godot::spatial {

namespace {
constexpr float k_tolerance = 0.0001f;
}

std::vector<Vec3> resample_by_arc_length(const std::vector<Vec3> &p_polyline, float p_spacing, bool p_closed) {
	if (p_polyline.size() < 2 || !(p_spacing > 0.0f)) {
		return p_polyline;
	}

	std::vector<Vec3> out;
	out.push_back(p_polyline[0]);
	float carried = 0.0f; // Distance walked since the last emitted point.
	const size_t count = p_polyline.size();
	const size_t segments = p_closed ? count : count - 1;
	for (size_t i = 0; i < segments; ++i) {
		Vec3 from = p_polyline[i];
		const Vec3 to = p_polyline[(i + 1) % count];
		float remaining = (to - from).length();
		while (remaining > 0.0f && carried + remaining >= p_spacing - k_tolerance) {
			const float step = p_spacing - carried;
			const float t = step / remaining;
			from = from + (to - from) * (t > 1.0f ? 1.0f : t);
			remaining -= step;
			carried = 0.0f;
			out.push_back(from);
		}
		carried += remaining > 0.0f ? remaining : 0.0f;
	}

	// A closed path ends where it started: do not repeat the first point.
	if (p_closed && out.size() > 1 && (out.back() - out.front()).length() < p_spacing * 0.5f) {
		out.pop_back();
	}
	return out;
}

} // namespace amplitude_godot::spatial
