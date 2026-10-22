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

#include <cmath>
#include <cstdint>

namespace amplitude_godot::spatial {

struct Vec2 {
	float x = 0.0f, y = 0.0f;
};

struct Vec3 {
	float x = 0.0f, y = 0.0f, z = 0.0f;

	constexpr Vec3() = default;
	constexpr Vec3(float p_x, float p_y, float p_z) :
			x(p_x), y(p_y), z(p_z) {}

	constexpr Vec3 operator+(const Vec3 &o) const { return { x + o.x, y + o.y, z + o.z }; }
	constexpr Vec3 operator-(const Vec3 &o) const { return { x - o.x, y - o.y, z - o.z }; }
	constexpr Vec3 operator-() const { return { -x, -y, -z }; }
	constexpr Vec3 operator*(float s) const { return { x * s, y * s, z * s }; }
	constexpr Vec3 operator/(float s) const { return { x / s, y / s, z / s }; }
	constexpr bool operator==(const Vec3 &o) const { return x == o.x && y == o.y && z == o.z; }
	constexpr bool operator!=(const Vec3 &o) const { return !(*this == o); }

	constexpr float dot(const Vec3 &o) const { return x * o.x + y * o.y + z * o.z; }
	constexpr Vec3 cross(const Vec3 &o) const { return { y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x }; }
	constexpr float length_squared() const { return dot(*this); }
	float length() const { return std::sqrt(length_squared()); }
	// Returns the zero vector for a zero-length input.
	Vec3 normalized() const {
		const float len = length();
		return len > 0.0f ? *this / len : Vec3();
	}
};

inline Vec3 operator*(float s, const Vec3 &v) { return v * s; }

// Orthonormal basis. Columns are the local axes expressed in world space (local -> world).
struct Mat3 {
	Vec3 x_axis{ 1, 0, 0 }, y_axis{ 0, 1, 0 }, z_axis{ 0, 0, 1 };

	Vec3 to_world(const Vec3 &p_local) const { return x_axis * p_local.x + y_axis * p_local.y + z_axis * p_local.z; }
	Vec3 to_local(const Vec3 &p_world) const { return { x_axis.dot(p_world), y_axis.dot(p_world), z_axis.dot(p_world) }; }
	Vec3 forward() const { return -z_axis; }
	Vec3 up() const { return y_axis; }
};

} // namespace amplitude_godot::spatial
