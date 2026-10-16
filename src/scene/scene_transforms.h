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

#include "runtime/amplitude_service.h"
#include "runtime/coordinates_godot.h"

#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cmath>

namespace amplitude_godot {

inline float scene_units_per_meter() {
	return AmplitudeService::get().config().units_per_meter;
}

/// 3D nodes: the Godot basis is converted directly.
inline SparkyStudios::Audio::Amplitude::AmVector3 scene_position(const godot::Transform3D &p_xform) {
	return to_am_position(p_xform.origin, scene_units_per_meter());
}

inline SparkyStudios::Audio::Amplitude::Orientation scene_orientation(const godot::Transform3D &p_xform) {
	return to_am_orientation(p_xform.basis);
}

/// 2D nodes lie on the horizontal plane: Vector2(x, y) maps to Vector3(x, depth, y) (depth defaults to 0), and the node
/// rotation turns the forward vector (the node's +X axis) around the up axis (+Y).
inline SparkyStudios::Audio::Amplitude::AmVector3 scene_position(const godot::Transform2D &p_xform, float p_depth, float p_units_per_meter) {
	return to_am_position(godot::Vector3(p_xform.columns[2].x, p_depth, p_xform.columns[2].y), p_units_per_meter);
}

inline SparkyStudios::Audio::Amplitude::AmVector3 scene_position(const godot::Transform2D &p_xform, float p_depth = 0.0f) {
	return scene_position(p_xform, p_depth, scene_units_per_meter());
}

inline SparkyStudios::Audio::Amplitude::Orientation scene_orientation(const godot::Transform2D &p_xform) {
	godot::Vector2 axis = p_xform.columns[0].normalized();
	if (axis.length_squared() == 0.0f) {
		axis = godot::Vector2(1.0f, 0.0f); // zero scale: fall back to +X
	}
	const float forward[3] = { axis.x, 0.0f, axis.y };
	const float up[3] = { 0.0f, 1.0f, 0.0f };
	return to_am_orientation(forward, up);
}

} // namespace amplitude_godot
