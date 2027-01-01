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

#include "runtime/coordinates.h"

#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace amplitude_godot {

inline SparkyStudios::Audio::Amplitude::AmVector3 to_am_position(const godot::Vector3 &p_position, float p_units_per_meter) {
	return to_am_position(p_position.x, p_position.y, p_position.z, p_units_per_meter);
}

inline godot::Vector3 to_godot_position(const SparkyStudios::Audio::Amplitude::AmVector3 &p_position, float p_units_per_meter) {
	const SparkyStudios::Audio::Amplitude::AmVector3 v = from_am_position(p_position, p_units_per_meter);
	return godot::Vector3(v[0], v[1], v[2]);
}

inline SparkyStudios::Audio::Amplitude::Orientation to_am_orientation(const godot::Basis &p_basis) {
	const godot::Vector3 forward = -p_basis.get_column(2);
	const godot::Vector3 up = p_basis.get_column(1);
	const float f[3] = { forward.x, forward.y, forward.z };
	const float u[3] = { up.x, up.y, up.z };
	return to_am_orientation(f, u);
}

} // namespace amplitude_godot
