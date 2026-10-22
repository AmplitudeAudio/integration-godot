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

#include <cstdint>
#include <vector>

namespace amplitude_godot::spatial {

constexpr float kBlockedEpsilon = 0.001f;
constexpr float kIndirectOpenThreshold = 0.1f;

// Clamps p_value to [0, 1].
inline float saturate(float p_value) {
	return p_value < 0.0f ? 0.0f : (p_value > 1.0f ? 1.0f : p_value);
}

// Transmission along one ray: 1 - Π(1 - saturate(a)). Every extra surface can only add obstruction.
float combine_transmission(const std::vector<float> &p_amounts);

// 1 up to p_full, falling linearly to 0 at p_max.
float distance_scale(float p_distance, float p_full, float p_max);

// Moves p_current toward p_target with separate attack (rising) and release (falling) time constants.
// A time constant of 0 snaps to the target.
float smooth_to(float p_current, float p_target, float p_dt, float p_attack, float p_release);

struct Classification {
	float obstruction = 0.0f;
	float occlusion = 0.0f;
};

// Direct blocked with an open indirect path is obstruction. Everything blocked is occlusion.
// Single ray mode never occludes.
Classification classify(float p_direct, bool p_any_indirect_open, bool p_multiple_rays);

// Deterministic points in the unit disk, cycled by the processor. A seed of 0 uses 0x9E3779B9.
std::vector<Vec2> make_disk_offsets(int p_count, uint32_t p_seed);

} // namespace amplitude_godot::spatial
