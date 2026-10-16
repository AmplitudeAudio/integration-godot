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

#include "runtime/coordinates.h"

#include <SparkyStudios/Audio/Amplitude/Math/CartesianCoordinateSystem.h>

namespace amplitude_godot {

using namespace SparkyStudios::Audio::Amplitude;

namespace {
const CartesianCoordinateSystem &godot_system() {
	static const CartesianCoordinateSystem system = CartesianCoordinateSystem::RightHandedYUp();
	return system;
}
} // namespace

AmVector3 to_am_position(float x, float y, float z, float units_per_meter) {
	const float scale = units_per_meter > 0.0f ? 1.0f / units_per_meter : 1.0f;
	const AmVector3 meters = { x * scale, y * scale, z * scale };
	return CartesianCoordinateSystem::ConvertToDefault(meters, godot_system());
}

AmVector3 from_am_position(const AmVector3 &position, float units_per_meter) {
	const float scale = units_per_meter > 0.0f ? units_per_meter : 1.0f;
	const AmVector3 meters = CartesianCoordinateSystem::Convert(position, CartesianCoordinateSystem::Default(), godot_system());
	return { meters[0] * scale, meters[1] * scale, meters[2] * scale };
}

Orientation to_am_orientation(const float forward[3], const float up[3]) {
	const AmVector3 f = CartesianCoordinateSystem::ConvertToDefault(AmVector3{ forward[0], forward[1], forward[2] }, godot_system());
	const AmVector3 u = CartesianCoordinateSystem::ConvertToDefault(AmVector3{ up[0], up[1], up[2] }, godot_system());
	return Orientation(f, u);
}

} // namespace amplitude_godot
