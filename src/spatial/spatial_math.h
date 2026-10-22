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

enum class ZoneKind { Box,
	Sphere,
	Capsule,
	Cone };

struct ZoneShape {
	ZoneKind kind = ZoneKind::Box;
	Vec3 center;
	Mat3 basis;
	// Box: half extents. Sphere: x = radius. Capsule: x = radius, y = half height including caps, axis = up().
	// Cone: center = apex, x = base radius, y = height, axis = forward().
	Vec3 extents;

	static ZoneShape box(const Vec3 &p_center, const Mat3 &p_basis, const Vec3 &p_half);
	static ZoneShape sphere(const Vec3 &p_center, float p_radius);
	static ZoneShape capsule(const Vec3 &p_center, const Mat3 &p_basis, float p_radius, float p_half_height);
	static ZoneShape cone(const Vec3 &p_apex, const Mat3 &p_basis, float p_radius, float p_height);
};

struct OrientedBox {
	Vec3 center;
	Mat3 basis;
	Vec3 half_extents;

	float volume() const { return 8.0f * half_extents.x * half_extents.y * half_extents.z; }
};

struct RoomCandidate {
	uint64_t id = 0;
	OrientedBox box;
};

// Inclusive of the surface.
bool contains(const OrientedBox &p_box, const Vec3 &p_point);
float distance_to(const OrientedBox &p_box, const Vec3 &p_point);
// 0 inside the zone.
float distance_to(const ZoneShape &p_zone, const Vec3 &p_point);
// 1 inside, linear falloff to 0 over p_blend, hard edge when p_blend <= 0. Never NaN.
float environment_factor(const ZoneShape &p_zone, float p_blend, const Vec3 &p_point);
float environment_factor(const OrientedBox &p_box, float p_blend, const Vec3 &p_point);
// The smallest containing room wins, ties keep the earlier one. Returns 0 when no room contains the point.
uint64_t pick_room(const std::vector<RoomCandidate> &p_rooms, const Vec3 &p_point);

} // namespace amplitude_godot::spatial
