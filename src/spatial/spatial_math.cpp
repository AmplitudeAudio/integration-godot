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

#include "spatial/spatial_math.h"

#include <algorithm>
#include <limits>

namespace amplitude_godot::spatial {

namespace {
float saturate(float p_v) {
	return std::clamp(p_v, 0.0f, 1.0f);
}

float non_negative(float p_v) {
	// Also maps NaN to 0.
	return p_v > 0.0f ? p_v : 0.0f;
}

float distance_2d(const Vec2 &p_a, const Vec2 &p_b) {
	return std::sqrt((p_a.x - p_b.x) * (p_a.x - p_b.x) + (p_a.y - p_b.y) * (p_a.y - p_b.y));
}

Vec2 sub_2d(const Vec2 &p_a, const Vec2 &p_b) {
	return { p_a.x - p_b.x, p_a.y - p_b.y };
}

float cross_2d(const Vec2 &p_a, const Vec2 &p_b) {
	return p_a.x * p_b.y - p_a.y * p_b.x;
}

// Distance from p to the segment ab, in 2D.
float segment_distance_2d(const Vec2 &p_p, const Vec2 &p_a, const Vec2 &p_b) {
	const Vec2 ab = sub_2d(p_b, p_a);
	const Vec2 ap = sub_2d(p_p, p_a);
	const float length_squared = ab.x * ab.x + ab.y * ab.y;
	const float t = length_squared > 0.0f ? saturate((ap.x * ab.x + ap.y * ab.y) / length_squared) : 0.0f;
	return distance_2d(p_p, Vec2{ p_a.x + ab.x * t, p_a.y + ab.y * t });
}

float cone_distance(const ZoneShape &p_zone, const Vec3 &p_point) {
	const float radius = p_zone.extents.x;
	const float height = p_zone.extents.y;
	const Vec3 axis = p_zone.basis.forward();
	const Vec3 local = p_point - p_zone.center;
	const float t = local.dot(axis);
	const float rho = (local - axis * t).length();
	const Vec2 p{ t, rho };

	if (height <= 0.0f) {
		// Flat disc at the apex, or a point.
		return segment_distance_2d(p, Vec2{ 0.0f, 0.0f }, Vec2{ 0.0f, radius });
	}
	if (radius <= 0.0f) {
		// Thin line from the apex to the base.
		return segment_distance_2d(p, Vec2{ 0.0f, 0.0f }, Vec2{ height, 0.0f });
	}

	// Half cross-section: apex, base centre, rim. Inside when p is on the same side of all three edges.
	const Vec2 a{ 0.0f, 0.0f }, b{ height, 0.0f }, c{ height, radius };
	const float s1 = cross_2d(sub_2d(b, a), sub_2d(p, a));
	const float s2 = cross_2d(sub_2d(c, b), sub_2d(p, b));
	const float s3 = cross_2d(sub_2d(a, c), sub_2d(p, c));
	const bool has_negative = s1 < 0.0f || s2 < 0.0f || s3 < 0.0f;
	const bool has_positive = s1 > 0.0f || s2 > 0.0f || s3 > 0.0f;
	if (!(has_negative && has_positive)) {
		return 0.0f;
	}
	return std::min(segment_distance_2d(p, a, b), std::min(segment_distance_2d(p, b, c), segment_distance_2d(p, c, a)));
}
} // namespace

ZoneShape ZoneShape::box(const Vec3 &p_center, const Mat3 &p_basis, const Vec3 &p_half) {
	ZoneShape zone;
	zone.kind = ZoneKind::Box;
	zone.center = p_center;
	zone.basis = p_basis;
	zone.extents = Vec3(non_negative(p_half.x), non_negative(p_half.y), non_negative(p_half.z));
	return zone;
}

ZoneShape ZoneShape::sphere(const Vec3 &p_center, float p_radius) {
	ZoneShape zone;
	zone.kind = ZoneKind::Sphere;
	zone.center = p_center;
	zone.extents = Vec3(non_negative(p_radius), 0.0f, 0.0f);
	return zone;
}

ZoneShape ZoneShape::capsule(const Vec3 &p_center, const Mat3 &p_basis, float p_radius, float p_half_height) {
	ZoneShape zone;
	zone.kind = ZoneKind::Capsule;
	zone.center = p_center;
	zone.basis = p_basis;
	zone.extents = Vec3(non_negative(p_radius), non_negative(p_half_height), 0.0f);
	return zone;
}

ZoneShape ZoneShape::cone(const Vec3 &p_apex, const Mat3 &p_basis, float p_radius, float p_height) {
	ZoneShape zone;
	zone.kind = ZoneKind::Cone;
	zone.center = p_apex;
	zone.basis = p_basis;
	zone.extents = Vec3(non_negative(p_radius), non_negative(p_height), 0.0f);
	return zone;
}

bool contains(const OrientedBox &p_box, const Vec3 &p_point) {
	const Vec3 local = p_box.basis.to_local(p_point - p_box.center);
	return std::fabs(local.x) <= p_box.half_extents.x && std::fabs(local.y) <= p_box.half_extents.y && std::fabs(local.z) <= p_box.half_extents.z;
}

float distance_to(const OrientedBox &p_box, const Vec3 &p_point) {
	const Vec3 local = p_box.basis.to_local(p_point - p_box.center);
	const Vec3 outside(std::max(std::fabs(local.x) - p_box.half_extents.x, 0.0f),
			std::max(std::fabs(local.y) - p_box.half_extents.y, 0.0f),
			std::max(std::fabs(local.z) - p_box.half_extents.z, 0.0f));
	return outside.length();
}

float distance_to(const ZoneShape &p_zone, const Vec3 &p_point) {
	switch (p_zone.kind) {
		case ZoneKind::Box:
			return distance_to(OrientedBox{ p_zone.center, p_zone.basis, p_zone.extents }, p_point);
		case ZoneKind::Sphere:
			return std::max((p_point - p_zone.center).length() - p_zone.extents.x, 0.0f);
		case ZoneKind::Capsule: {
			const float radius = p_zone.extents.x;
			const float half_segment = std::max(p_zone.extents.y - radius, 0.0f);
			const Vec3 axis = p_zone.basis.up();
			const Vec3 local = p_point - p_zone.center;
			const float along = std::clamp(local.dot(axis), -half_segment, half_segment);
			return std::max((local - axis * along).length() - radius, 0.0f);
		}
		case ZoneKind::Cone:
			return cone_distance(p_zone, p_point);
	}
	return 0.0f;
}

float environment_factor(const ZoneShape &p_zone, float p_blend, const Vec3 &p_point) {
	const float distance = distance_to(p_zone, p_point);
	if (!(distance > 0.0f)) {
		return 1.0f;
	}
	if (!(p_blend > 0.0f)) {
		return 0.0f;
	}
	return saturate(1.0f - distance / p_blend);
}

float environment_factor(const OrientedBox &p_box, float p_blend, const Vec3 &p_point) {
	return environment_factor(ZoneShape::box(p_box.center, p_box.basis, p_box.half_extents), p_blend, p_point);
}

uint64_t pick_room(const std::vector<RoomCandidate> &p_rooms, const Vec3 &p_point) {
	uint64_t best = 0;
	float best_volume = std::numeric_limits<float>::max();
	for (const RoomCandidate &room : p_rooms) {
		if (!contains(room.box, p_point)) {
			continue;
		}
		const float volume = room.box.volume();
		if (volume < best_volume) {
			best_volume = volume;
			best = room.id;
		}
	}
	return best;
}

} // namespace amplitude_godot::spatial
