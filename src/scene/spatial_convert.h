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

#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cmath>

namespace godot {

// Godot types to spatial space (see the spec, "Spatial space"). A non-positive units_per_meter counts as 1, like the
// SDK coordinate helpers do.
inline float spatial_scale(float p_units_per_meter) {
	return p_units_per_meter > 0.0f ? 1.0f / p_units_per_meter : 1.0f;
}

inline amplitude_godot::spatial::Vec3 to_spatial(const Vector3 &p_global_pos, float p_units_per_meter) {
	const float s = spatial_scale(p_units_per_meter);
	return { p_global_pos.x * s, p_global_pos.y * s, p_global_pos.z * s };
}

/// A 2D position lifts to (x, depth, y).
inline amplitude_godot::spatial::Vec3 to_spatial_2d(const Vector2 &p_global_pos, float p_depth, float p_units_per_meter) {
	return to_spatial(Vector3(p_global_pos.x, p_depth, p_global_pos.y), p_units_per_meter);
}

/// Columns are orthonormalised, so a scaled node still gives a rotation.
inline amplitude_godot::spatial::Mat3 basis_to_spatial(const Basis &p_basis) {
	// A zero-scale basis cannot be orthonormalised (NaN axes): use the identity, like the 2D case falls back to +X.
	const bool degenerate = p_basis.get_column(0).length_squared() == 0.0f || p_basis.get_column(1).length_squared() == 0.0f || p_basis.get_column(2).length_squared() == 0.0f;
	const Basis b = degenerate ? Basis() : p_basis.orthonormalized();
	const auto column = [&b](int p_i) {
		const Vector3 c = b.get_column(p_i);
		return amplitude_godot::spatial::Vec3(c.x, c.y, c.z);
	};
	amplitude_godot::spatial::Mat3 m;
	m.x_axis = column(0);
	m.y_axis = column(1);
	m.z_axis = column(2);
	return m;
}

/// Forward is (cos a, 0, sin a) and up is (0, 1, 0): z = -forward and x = up x z, which keeps the basis right-handed.
inline amplitude_godot::spatial::Mat3 basis_to_spatial_2d(float p_global_rotation) {
	using amplitude_godot::spatial::Vec3;
	const Vec3 forward(std::cos(p_global_rotation), 0.0f, std::sin(p_global_rotation));
	const Vec3 up(0.0f, 1.0f, 0.0f);
	amplitude_godot::spatial::Mat3 m;
	m.z_axis = -forward;
	m.y_axis = up;
	m.x_axis = up.cross(m.z_axis);
	return m;
}

} // namespace godot
